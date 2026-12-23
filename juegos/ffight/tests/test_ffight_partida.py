"""G6: jugando de verdad (`ffightrun --avanzar`) todos los sets pasan el nivel 1 y la partida del set padre es la de MAME.

    python -m unittest discover -s juegos/ffight/tests -p "test_*.py"

Con CPS1_ROMS (la carpeta que contiene ffight/); la comparación pide además MAME_EXE y, si los clones no están junto al padre,
MAME_ROMPATH. Sin ellas se saltan.
"""
import concurrent.futures
import os
import sys
import tempfile
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(JUEGO))
sys.path.insert(0, os.path.join(RAIZ, "placas", "cps1", "tests"))
import test_cps1 as placa  # noqa: E402

NIVEL = "ff80c1"                    # número de nivel en la RAM de trabajo: 0 en el primero
FOTOGRAMAS = 30000                  # el set más lento (ffightjh) pasa el nivel 1 hacia el 28 800
MUESTRAS = 22000                    # entradas a la IRQ comparadas con MAME: el nivel 1 entero y el comienzo del 2


class Partida(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.roms = os.environ.get("CPS1_ROMS")
        if not cls.roms:
            raise unittest.SkipTest("sin CPS1_ROMS")
        cc = placa.compilador()
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        ext = ".exe" if os.name == "nt" else ""
        tabla = os.path.join(JUEGO, "src", "ffight_sets.c")
        cls.check, cls.run_ = (os.path.join(cls.dir.name, n + ext) for n in ("ffightcheck", "ffightrun"))
        placa.compilar(cc, cls.check, [os.path.join(placa.PLACA, "tools", "cps1check.c"), tabla])
        placa.compilar(cc, cls.run_, [os.path.join(placa.PLACA, "tools", "cps1run.c"), tabla])

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def jugar(self, s, *extra):
        return placa.ejecutar([self.run_, os.path.join(self.roms, "ffight"), "--set", s, "--avanzar"] + list(extra),
                              timeout=900)

    def test_cada_set_pasa_el_primer_nivel(self):
        sets = placa.ejecutar([self.check, "--listar"]).stdout.split()
        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as hilos:
            res = dict(zip(sets, hilos.map(
                lambda s: self.jugar(s, "--frames", str(FOTOGRAMAS), "--anotar-ram", NIVEL), sets)))
        for s, r in res.items():
            with self.subTest(set=s):
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                self.assertIn(": 00 -> 01\n", r.stdout)

    def test_la_partida_es_la_de_mame(self):
        mame = os.environ.get("MAME_EXE")
        if not mame:
            self.skipTest("sin MAME_EXE")
        rompath = os.environ.get("MAME_ROMPATH") or ";".join([os.path.join(self.roms, "ffight"), self.roms])
        for n_jug in ("1", "2"):
            with self.subTest(jugadores=n_jug), tempfile.TemporaryDirectory() as d:
                nuestro, suyo = os.path.join(d, "nuestro.txt"), os.path.join(d, "mame.txt")
                r = self.jugar("ffight", "--jugadores", n_jug, "--dump-frames", nuestro, "--dump-samples", str(MUESTRAS))
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
                env = dict(os.environ, MAME_SALIDA=d.replace("\\", "/"), MAME_VOLCADO=suyo.replace("\\", "/"),
                           MAME_IRQS=str(MUESTRAS), MAME_JUEGO="ffight", MAME_HASTA=str(MUESTRAS + 1500),
                           MAME_ENTRADA="avanzar", MAME_JUGADORES=n_jug)
                m = placa.ejecutar([mame, "ffight", "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle",
                                    "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script",
                                    os.path.join(placa.PLACA, "mame", "volcado_cuadros.lua")], cwd=d, env=env, timeout=900)
                self.assertTrue(os.path.exists(suyo), "MAME no escribió el volcado: " + m.stdout + m.stderr)
                c = placa.ejecutar([sys.executable, os.path.join(RAIZ, "tools", "oraculo", "oraculo.py"), "comparar", suyo,
                                    nuestro], env=dict(os.environ, PYTHONUTF8="1"))
                for ruta in (nuestro, suyo):
                    with open(ruta, encoding="utf-8") as f:
                        self.assertIn("# fin cuadros %d " % MUESTRAS, f.read()[-200:], ruta)
                self.assertEqual(c.returncode, 0, c.stdout)


if __name__ == "__main__":
    unittest.main()
