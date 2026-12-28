"""Pruebas de mame_guardado.py con un MAME de mentira: qué corrida se repite, cuál sale de lo guardado y qué no se guarda. Sin ROM ni MAME."""
import contextlib
import glob
import io
import os
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mame_guardado  # noqa: E402

# Anota que corrió y deja un volcado con lo que recibió, dentro de una carpeta como la de las capturas
FALSO = """import os, sys
with open(os.environ["VECES"], "a") as f:
    f.write("x")
os.makedirs("snap", exist_ok=True)
with open(os.path.join("snap", "volcado.txt"), "w") as f:
    f.write(os.environ.get("MAME_DATO", ""))
if os.environ.get("FUERA"):
    open(os.environ["FUERA"], "w").close()
print("corrió " + os.environ.get("DICE", ""))
sys.exit(int(os.environ.get("CODIGO", "0")))
"""


def escribir(texto, *ruta):
    ruta = os.path.join(*ruta)
    os.makedirs(os.path.dirname(ruta), exist_ok=True)
    with open(ruta, "w", encoding="utf-8", newline="\n") as f:
        f.write(texto)
    return ruta


class MameGuardado(unittest.TestCase):
    def setUp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        self.d = d.name
        self.guardado = os.path.join(self.d, "guardado")
        self.falso = escribir(FALSO, self.d, "falso.py")
        self.guion = escribir('local aqui = ""\ndofile(aqui .. "../otro.lua")\n', self.d, "guiones", "mame", "guion.lua")
        escribir('os.getenv("OTRA")\n', self.d, "guiones", "otro.lua")
        for n in ("padre/a.bin", "padre/clon/b.bin", "ajeno/c.bin"):
            escribir("rom", self.d, "roms", *n.split("/"))
        self.veces = escribir("", self.d, "veces")
        self.entorno = mock.patch.dict(os.environ, {"MAME_GUARDADO": self.guardado})
        self.entorno.start()
        self.addCleanup(self.entorno.stop)

    def corre(self, *opciones, antes=None, **variables):
        """Una corrida en su propia carpeta: (si MAME corrió de verdad, su resultado, la carpeta)."""
        carpeta = tempfile.mkdtemp(dir=self.d)
        for nombre, texto in (antes or {}).items():
            escribir(texto, carpeta, *nombre.split("/"))
        cuantas = os.path.getsize(self.veces)
        env = dict(os.environ, PYTHONUTF8="1", VECES=self.veces)
        env.update({v: x.replace("{d}", carpeta) for v, x in variables.items()})
        roms = os.path.join(self.d, "roms")
        self.avisos = io.StringIO()
        with contextlib.redirect_stderr(self.avisos):
            r = mame_guardado.correr([sys.executable, self.falso, "clon", "-rompath", "%s;%s" % (os.path.join(roms, "padre"), roms),
                                      "-autoboot_script", self.guion, *(o.replace("{d}", carpeta) for o in opciones)],
                                     carpeta, env, {"clon", "padre"}, 60)
        return os.path.getsize(self.veces) > cuantas, r, carpeta

    def corrio(self, *opciones, **kw):
        return self.corre(*opciones, **kw)[0]

    def test_la_segunda_corrida_igual_sale_de_lo_guardado(self):
        for forma in ("{d}/suyo.txt", "{d}\\suyo.txt") if os.name == "nt" else ("{d}/suyo.txt",):
            opciones = dict(MAME_DATO="hola", MAME_VOLCADO=forma)
            una, r1, _ = self.corre("-snapshot_directory", "{d}", **opciones)
            otra, r2, carpeta = self.corre("-snapshot_directory", "{d}", **opciones)
            self.assertEqual((una, otra), (True, False))
            self.assertEqual((r2.returncode, r2.stdout, r2.stderr), (r1.returncode, r1.stdout, r1.stderr))
            with open(os.path.join(carpeta, "snap", "volcado.txt"), encoding="utf-8") as f:
                self.assertEqual(f.read(), "hola")
        self.assertEqual(os.listdir(self.guardado), ["clon"])

    def test_dice_con_que_sets_corrio(self):
        """La corrida nueva y la guardada, pero no la que falló; y decirlo no cambia la huella."""
        self.assertTrue(self.corrio())
        lista = os.path.join(self.d, "sets")
        with mock.patch.dict(os.environ, SETS_CON_MAME=lista):
            self.assertFalse(self.corrio())
            self.assertTrue(self.corrio(MAME_DATO="otro"))
            self.assertTrue(self.corrio(CODIGO="3", MAME_DATO="mal"))
        with open(lista, encoding="utf-8") as f:
            self.assertEqual(f.read(), "clon\nclon\n")

    def test_lo_que_cambia_lo_que_deja_mame_lo_hace_correr(self):
        self.assertTrue(self.corrio())
        programa = {"programa.bin": "uno"}
        self.assertTrue(self.corrio(MAME_DATO="2"), "una variable MAME_")
        self.assertTrue(self.corrio(OTRA="2"), "una variable que lee un guion cargado por el guion")
        self.assertTrue(self.corrio("-norotate"), "una opción")
        self.assertTrue(self.corrio(antes={"cfg/clon.cfg": "uno"}), "la configuración")
        self.assertTrue(self.corrio(antes={"cfg/clon.cfg": "dos"}), "otra configuración")
        self.assertTrue(self.corrio(antes=programa, MAME_PROGRAMA="{d}/programa.bin"), "un archivo que recibe")
        self.assertTrue(self.corrio(antes={"programa.bin": "dos"}, MAME_PROGRAMA="{d}/programa.bin"), "otro contenido del archivo")
        self.assertFalse(self.corrio(antes=programa, MAME_PROGRAMA="{d}/programa.bin"))
        for n in ("roms/padre/a.bin", "roms/padre/clon/b.bin", "roms/padre/clon.zip", "guiones/mame/guion.lua", "guiones/otro.lua"):
            with self.subTest(cambia=n):
                ruta = os.path.join(self.d, *n.split("/"))
                viejo = ""
                if os.path.exists(ruta):
                    with open(ruta, encoding="utf-8") as f:
                        viejo = f.read()
                escribir(viejo + "\n-- otra cosa\n", ruta)
                self.assertTrue(self.corrio())
                self.assertFalse(self.corrio())

    def test_lo_que_no_lo_cambia_no_lo_hace_correr(self):
        self.assertTrue(self.corrio())
        escribir("otra rom", self.d, "roms", "ajeno", "c.bin")
        movida, _, carpeta = self.corre(antes={"nuestro.txt": "lo nuestro"}, CUALQUIERA="1")
        self.assertFalse(movida)
        with open(os.path.join(carpeta, "nuestro.txt"), encoding="utf-8") as f:
            self.assertEqual(f.read(), "lo nuestro")

    def test_lo_nuestro_no_se_guarda(self):
        self.assertTrue(self.corrio(antes={"nuestro.txt": "lo nuestro"}))
        otra, _, carpeta = self.corre()
        self.assertFalse(otra)
        self.assertEqual(os.listdir(carpeta), ["snap"])

    def test_no_se_guarda_una_corrida_que_fallo(self):
        for variables in ({"CODIGO": "3"}, {"DICE": "[LUA ERROR]"}):
            for _ in range(2):
                corrio, r, _ = self.corre(**variables)
                self.assertTrue(corrio)
                self.assertEqual(r.returncode, int(variables.get("CODIGO", "0")))
        self.assertEqual(glob.glob(os.path.join(self.guardado, "*", "*")), [])

    def test_no_se_guarda_si_no_se_sabe_de_que_depende(self):
        fuera = os.path.join(self.d, "fuera.txt")
        for _ in range(2):
            if os.path.exists(fuera):
                os.remove(fuera)
            self.assertTrue(self.corrio(MAME_VOLCADO=fuera, FUERA=fuera))
            self.assertIn("fuera de su carpeta", self.avisos.getvalue())
        escribir('dofile(os.getenv("OTRA"))\nrequire("json")\n', self.guion)
        for _ in range(2):
            self.assertTrue(self.corrio())
            self.assertIn("carga otro guion", self.avisos.getvalue())
        self.assertFalse(os.path.exists(self.guardado))

    def test_uno_danado_se_vuelve_a_hacer(self):
        self.assertTrue(self.corrio(MAME_DATO="hola" * 100))
        archivo, = glob.glob(os.path.join(self.guardado, "clon", "*.zip"))
        with open(archivo, "rb") as f:
            bueno = f.read()
        for malo in (b"", bueno[:len(bueno) // 2], bueno.replace(b"snap", b"sn/p", 1), bytes(len(bueno))):
            with open(archivo, "wb") as f:
                f.write(malo)
            self.assertTrue(self.corrio(MAME_DATO="hola" * 100))
            self.assertIn("MAME corre otra vez", self.avisos.getvalue())
            self.assertFalse(self.corrio(MAME_DATO="hola" * 100))
        self.assertEqual(len(os.listdir(os.path.dirname(archivo))), 1)

    def test_sin_la_variable_mame_corre_siempre(self):
        del os.environ["MAME_GUARDADO"]
        self.assertTrue(self.corrio())
        self.assertTrue(self.corrio())
        self.assertFalse(os.path.exists(self.guardado))

    def test_si_no_se_puede_guardar_la_prueba_sigue(self):
        os.environ["MAME_GUARDADO"] = self.falso       # un archivo, no una carpeta
        corrio, r, _ = self.corre()
        self.assertTrue(corrio)
        self.assertEqual(r.returncode, 0)
        self.assertIn("no se pudo guardar", self.avisos.getvalue())

    def test_se_sabe_que_cargan_los_guiones_de_todos_los_juegos(self):
        guiones = [r for d in ("juegos/*", "placas/*") for r in glob.glob(os.path.join(mame_guardado.RAIZ, *d.split("/"), "mame", "*.lua"))]
        self.assertGreater(len(guiones), 50)
        for r in guiones:
            with self.subTest(guion=os.path.relpath(r, mame_guardado.RAIZ)):
                cargados = mame_guardado._guiones(r)
                if os.sep + "juegos" + os.sep in r and os.path.basename(r).startswith("volcado"):
                    self.assertIn(os.path.join(mame_guardado.RAIZ, "placas", "comun", "mame", "entrada.lua"), cargados)


if __name__ == "__main__":
    unittest.main()
