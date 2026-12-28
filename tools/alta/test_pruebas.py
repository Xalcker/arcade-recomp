"""Pruebas de qué juegos elige `tools/pruebas.py`, con los del repo, y de cuándo los anota como comparados con MAME. Sin ROM ni MAME.

    uv run python -m unittest discover -s tools/alta -p "test_pruebas.py"
"""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import unittest
import unittest.mock

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import pruebas  # noqa: E402


class Afectados(unittest.TestCase):
    def test_cada_juego_dice_su_placa_y_sus_nucleos(self):
        usos = pruebas.usos()
        self.assertEqual(usos["sf2"][0], "cps1")
        self.assertIsNone(usos["xmen"][0])
        for juego, (_, nucleos) in usos.items():
            with self.subTest(juego=juego):
                self.assertLessEqual({"crc32", "estado", "png", "sha1", "gen"}, nucleos)
                self.assertEqual(len([n for n in nucleos if n in ("m68k_gen", "konami_gen", "m6809_gen")]) + (nucleos >= {"bus_z80", "z80_gen"}), 1)

    def test_los_que_usan_lo_que_cambio(self):
        for rutas, juegos in (
                ([], set()),
                (["README.md", "docs/LECCIONES.md", "juegos/xmen/README.md", ".claude/skills/alta-juego/SKILL.md"], set()),
                (["nucleos/z80/test_z80.py", "nucleos/z80/PROCEDENCIA.md", "placas/comun/tests/test_reparto.c", "arcade/src/a.c"], set()),
                (["tools/alta/nuevo_juego.py", "tools/alta/test_alta.py", "tools/pruebas.py"], set()),
                (["placas/comun/plantilla_z80/driver.c", "placas/namco-pacman/plantilla/mame/irq.lua"], set()),
                (["juegos/xmen/ficha.md"], {"xmen"}),
                (["juegos/xmen/ESTADO.md", "juegos/pengo/src/pengo.h"], {"xmen", "pengo"}),
                (["juegos/no_esta/driver.c"], set()),
                (["nucleos/ym3812/opl2.c"], {"snowbros"})):
            with self.subTest(rutas=rutas):
                self.assertEqual(pruebas.afectados(rutas), juegos)

    def test_quienes_usan_un_archivo(self):
        todos = set(pruebas.usos())
        de_cps1, de_neogeo, de_pacman = ({j for j, (placa, _) in pruebas.usos().items() if placa == p}
                                         for p in ("cps1", "neogeo", "namco-pacman"))
        for ruta, juegos in (
                ("docs/PLAN.md", set()),
                ("juegos/xmen/src/xmen.c", {"xmen"}),
                ("placas/cps1/src/cps1.h", de_cps1),
                ("placas/konami-tmnt2/kt2.cmake", {"tmnt2", "ssriders"}),
                ("nucleos/namco_wsg/namco_wsg.c", de_pacman | {"pengo"}),
                ("nucleos/m68k/m68k.c", de_cps1 | de_neogeo | {"snowbros", "ssriders", "tmnt2", "xmen"}),
                ("nucleos/m68k/metrica.h", todos),
                ("placas/comun/src/planificador.c", todos),
                ("tools/oraculo/oraculo.py", todos)):
            with self.subTest(ruta=ruta):
                self.assertEqual(pruebas.quienes(ruta), juegos)

    def placas(self, juegos):
        return sorted(pruebas.usos()[j][0] or j for j in juegos)

    def test_de_lo_que_comparten_varios_basta_un_juego_por_placa(self):
        todas = sorted({placa or j for j, (placa, _) in pruebas.usos().items()})
        for ruta, placas in (
                ("placas/cps1/src/cps1.h", ["cps1"]),
                ("placas/konami-tmnt2/kt2.cmake", ["konami-tmnt2"]),
                ("nucleos/namco_wsg/namco_wsg.c", ["namco-pacman", "pengo"]),
                ("nucleos/m68k/m68k.c", ["cps1", "konami-tmnt2", "neogeo", "snowbros", "xmen"]),
                ("nucleos/m68k/metrica.h", todas), ("placas/comun/src/planificador.c", todas), ("tools/oraculo/oraculo.py", todas),
                ("tools/alta/validar_juego.py", todas), ("placas/comun/tests/compuertas.py", todas), ("placas/comun/tools/dips_menu.py", todas),
                ("placas/comun/mame/captura.lua", todas), ("placas/comun/comun.cmake", todas), ("nucleos/nucleos.cmake", todas),
                ("frontal/src/ventana.c", todas)):
            with self.subTest(ruta=ruta):
                juegos = pruebas.afectados([ruta])
                self.assertEqual(self.placas(juegos), placas)
                self.assertLessEqual(juegos, pruebas.quienes(ruta))

    def test_el_juego_que_cambio_es_el_de_su_placa(self):
        todas = self.placas(pruebas.afectados(["tools/oraculo/oraculo.py"]))
        juegos = pruebas.afectados(["tools/oraculo/oraculo.py", "juegos/sf2ce/ficha.md", "juegos/puckman/src/a.c"])
        self.assertLessEqual({"sf2ce", "puckman"}, juegos)
        self.assertEqual(self.placas(juegos), todas)

    def test_si_el_que_cambio_no_usa_lo_compartido_se_agrega_otro_de_su_placa(self):
        """sf2 no prueba un núcleo que solo lleva ffight, aunque sean de la misma placa; y lo que usan menos juegos elige por lo demás."""
        usos = {"sf2": ("cps1", {"m68k"}), "ffight": ("cps1", {"m68k", "raro"}), "varth": ("cps1", {"m68k"}), "xmen": (None, {"m68k"})}
        with unittest.mock.patch.object(pruebas, "usos", lambda: usos):
            self.assertEqual(pruebas.afectados(["juegos/sf2/src/a.c", "nucleos/raro/raro.c"]), {"sf2", "ffight"})
            self.assertEqual(pruebas.afectados(["nucleos/m68k/m68k.c", "nucleos/raro/raro.c"]), {"ffight", "xmen"})

    def test_de_cps1_se_piden_solo_los_elegidos(self):
        de_cps1 = {j for j, (placa, _) in pruebas.usos().items() if placa == "cps1"}
        self.assertEqual(pruebas.solo_de_cps1({"varth", "xmen", "1941"}), {"CPS1_JUEGOS": "1941 varth"})
        self.assertEqual(pruebas.solo_de_cps1(de_cps1 | {"xmen"}), {})

    def test_lo_que_cambio_se_cuenta_desde_que_salio_la_rama(self):
        """Lo que entró después en la otra rama no es de esta."""
        with tempfile.TemporaryDirectory() as d:
            def git(*args):
                subprocess.run(["git", "-c", "user.name=x", "-c", "user.email=x@example.com", "-c", "commit.gpgsign=false"] + list(args), cwd=d,
                               check=True, capture_output=True)

            def escribir(nombre):
                with open(os.path.join(d, nombre), "w", encoding="utf-8") as f:
                    f.write(nombre)
            git("init", "-q", "-b", "principal")
            for rama, nombre in (("principal", "base.c"), ("mia", "mio.c"), ("principal", "de_otro.c")):
                if rama != "principal":
                    git("switch", "-q", "-c", rama)
                elif nombre != "base.c":
                    git("switch", "-q", rama)
                escribir(nombre)
                git("add", nombre)
                git("commit", "-q", "-m", nombre)
            git("switch", "-q", "mia")
            escribir("sin_git.c")
            with unittest.mock.patch.object(pruebas, "RAIZ", d):
                self.assertEqual(sorted(pruebas.cambiados("principal")), ["mio.c", "sin_git.c"])
                with self.assertRaises(SystemExit):
                    pruebas.cambiados("no_existe")

    def test_lo_que_un_nucleo_incluye_cuenta(self):
        self.assertLessEqual({"simpsons", "ddragon"}, pruebas.quienes("nucleos/familia6809/familia6809_ops.h"))
        self.assertIn("ffight", pruebas.quienes("nucleos/oki_adpcm/oki_adpcm.h"))
        self.assertIn("snowbros", pruebas.quienes("nucleos/ym2151/opm_tablas.h"))
        self.assertNotIn("simpsons", pruebas.quienes("nucleos/m68k_gen/m68k_gen.c"))

    def test_lo_corto_corre_siempre(self):
        tareas = [(n, []) for n in ("pruebas de tools/alta", "pruebas de nucleos/z80", "pruebas de frontal/tests", "pruebas de placas/comun/tests",
                                    "pruebas de placas/cps1/tests", "pruebas de juegos/xmen/tests", "compilación y ctest de xmen",
                                    "compilación y ctest de sf2")]
        self.assertEqual([n for n, _ in pruebas.de_los_juegos(tareas, {"xmen"})],
                         [n for n, _ in tareas if "cps1" not in n and "sf2" not in n])
        self.assertEqual([n for n, _ in pruebas.de_los_juegos(tareas, {"sf2"})], [n for n, _ in tareas if "xmen" not in n])


class Comparados(unittest.TestCase):
    """Cuándo se anota un juego como comparado con MAME y cuándo vuelve a estar pendiente, con un repo de mentira de dos juegos."""

    def setUp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        self.d = d.name
        for ruta in ("nucleos/raro/raro.c", "placas/comun/src/a.c", "tools/oraculo/oraculo.py", "docs/PLAN.md"):
            self.escribir(ruta, "antes")
        for juego, sets in (("uno", ("uno", "unoa")), ("dos", ("dos",))):
            self.escribir("juegos/%s/juego.json" % juego, json.dumps({"sets": [{"set": s} for s in sets]}))
            self.escribir("juegos/%s/ESTADO.md" % juego, "antes")
            self.escribir("juegos/%s/CMakeLists.txt" % juego, "")
        quien = ("-c", "user.name=x", "-c", "user.email=x@example.com", "-c", "commit.gpgsign=false")
        for orden in (("init", "-q"), ("add", "-A"), (*quien, "commit", "-qm", "x")):
            subprocess.run(["git", *orden], cwd=self.d, check=True, capture_output=True)
        for parche in (unittest.mock.patch.object(pruebas, "RAIZ", self.d),
                       unittest.mock.patch.object(pruebas, "usos", lambda: {"uno": (None, {"raro"}), "dos": (None, set())})):
            parche.start()
            self.addCleanup(parche.stop)

    def escribir(self, ruta, texto):
        ruta = os.path.join(self.d, *ruta.split("/"))
        os.makedirs(os.path.dirname(ruta), exist_ok=True)
        with open(ruta, "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)

    def tareas(self, juego, *sets, codigo=0):
        """Las de un juego. Sus pruebas dicen que MAME corrió con esos sets, como hace mame_guardado.py, y salen con ese código."""
        prueba = "import os, sys; open(os.environ['SETS_CON_MAME'], 'a').write(%r); sys.exit(%d)" % ("".join(s + "\n" for s in sets), codigo)
        return [("pruebas de juegos/%s/tests" % juego, [[sys.executable, "-c", prueba]]), (pruebas.COMPILA % juego, [[sys.executable, "-c", ""]])]

    def corre(self, tareas, *juegos, mame="mame.exe", hilos=2):
        with contextlib.redirect_stdout(io.StringIO()) as salida:
            fallos = pruebas.correr_tareas(tareas, set(juegos), dict(os.environ, MAME_EXE=mame), hilos)
        return fallos, salida.getvalue()

    def test_un_juego_comparado_deja_de_estar_pendiente_hasta_que_cambia(self):
        self.assertEqual(pruebas.pendientes(), ["dos", "uno"])
        self.assertEqual(self.corre(self.tareas("uno", "uno", "unoa") + self.tareas("dos", "dos"), "uno", "dos")[0], [])
        self.assertEqual(pruebas.pendientes(), [])
        self.assertRegex(pruebas.anotado("uno")["commit"], r"^[0-9a-f]{7,}$")
        for ruta, faltan in (("docs/PLAN.md", []), ("juegos/uno/ESTADO.md", []), ("tools/oraculo/oraculo.py", []), ("nucleos/raro/raro.c", ["uno"]),
                             ("juegos/dos/src/nuevo.c", ["dos", "uno"])):
            with self.subTest(ruta=ruta):
                self.escribir(ruta, "después")
                self.assertEqual(pruebas.pendientes(), faltan)
        self.escribir("nucleos/raro/raro.c", "antes")
        self.assertEqual(pruebas.pendientes(), ["dos"], "si vuelve a ser como se comparó, no hace falta repetirlo")

    def test_que_entra_en_la_huella(self):
        """Lo que va dentro de los juegos, también el recompilador de la placa, y no las pruebas de una placa ni lo de placas/comun que no se compila."""
        for ruta, entra in (("placas/cps1/src/cps1.c", True), ("placas/cps1/tools/cps1recomp.c", True), ("placas/cps1/tests/test_cps1.py", False),
                            ("placas/comun/src/planificador.c", True), ("placas/comun/tests/compuertas.py", False), ("nucleos/m68k/m68k.c", True),
                            ("placas/comun/tools/dips_menu.py", False), ("placas/comun/comun.cmake", False), ("frontal/src/ventana.c", False)):
            with self.subTest(ruta=ruta):
                self.assertEqual(not pruebas.HERRAMIENTAS.search(ruta), entra)

    def test_el_fin_de_linea_no_cuenta(self):
        antes = pruebas.huellas()
        self.escribir("nucleos/raro/raro.c", "a\nb\n")
        con_lf = pruebas.huellas()
        self.escribir("nucleos/raro/raro.c", "a\r\nb\r\n")
        self.assertEqual(pruebas.huellas(), con_lf)
        self.assertNotEqual(con_lf["uno"], antes["uno"])
        self.assertEqual(con_lf["dos"], antes["dos"])

    def test_no_se_anota_lo_que_no_se_comparo_entero(self):
        todos = ("uno", "unoa")
        for caso, tareas, mame in (("falló", self.tareas("uno", *todos, codigo=1), "mame.exe"), ("sin MAME", self.tareas("uno", *todos), ""),
                                   ("sin ROM", self.tareas("uno"), "mame.exe"), ("faltó un set", self.tareas("uno", "uno"), "mame.exe"),
                                   ("no se compiló", self.tareas("uno", *todos)[:1], "mame.exe")):
            for hilos in (1, 2):
                with self.subTest(caso=caso, hilos=hilos):
                    fallos, salida = self.corre(tareas, "uno", mame=mame, hilos=hilos)
                    self.assertEqual(pruebas.anotado("uno"), {})
                    self.assertEqual(bool(fallos), caso == "falló")
                    self.assertEqual("faltó correr en MAME unoa" in salida, caso == "faltó un set")

    def test_no_se_anota_si_cambio_mientras_se_probaba(self):
        tareas = self.tareas("dos", "dos")
        tareas[1][1].append([sys.executable, "-c", "open('juegos/dos/otro.c', 'w').close()"])
        self.assertIn("cambió mientras se probaba", self.corre(tareas, "dos")[1])
        self.assertEqual(pruebas.anotado("dos"), {})

    def test_lo_que_tardo_se_sabe_si_se_probo_solo(self):
        with unittest.mock.patch.object(pruebas, "usos", lambda: {"uno": ("cps1", set()), "dos": ("cps1", set())}):
            hechas = {"pruebas de placas/cps1/tests": (True, 100, {"uno", "unoa", "dos"}), pruebas.COMPILA % "uno": (True, 5, set()),
                      pruebas.COMPILA % "dos": (True, 7, set())}
            self.assertEqual(pruebas.comparados(hechas, {"uno", "dos"}), {"uno": (set(), None), "dos": (set(), None)})
            self.assertEqual(pruebas.comparados(hechas, {"dos"}), {"dos": (set(), 107)})
        pruebas.anotar("dos", "a", "b", 107)
        pruebas.anotar("dos", "c", "d", None)
        self.assertEqual(pruebas.anotado("dos")["segundos"], 107, "si no se sabe, queda lo de la vez anterior")

    def test_repetirlo_no_cambia_lo_anotado(self):
        pruebas.anotar("dos", "a", "primero", None)
        pruebas.anotar("dos", "a", "segundo", 90)
        self.assertEqual((pruebas.anotado("dos")["commit"], pruebas.anotado("dos")["segundos"]), ("primero", 90), "solo lo que faltaba")
        antes = pruebas.leer("juegos/dos/comparado.json")
        pruebas.anotar("dos", "a", "tercero", 200)
        self.assertEqual(pruebas.leer("juegos/dos/comparado.json"), antes)
        pruebas.anotar("dos", "b", "cuarto", 200)
        self.assertEqual((pruebas.anotado("dos")["commit"], pruebas.anotado("dos")["segundos"]), ("cuarto", 200))

    def test_los_pendientes_se_comparan_mientras_quepan(self):
        pruebas.anotar("dos", "vieja", "abc1234", 600)
        entorno = dict(os.environ, MAME_EXE="mame.exe", UNO_ROMS=self.d, DOS_ROMS=self.d)
        tareas = self.tareas("uno", "uno", "unoa") + self.tareas("dos", "dos")
        for minutos, faltan in ((0, ["uno", "dos"]), (5, ["dos"]), (11, [])):
            with self.subTest(minutos=minutos), contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(pruebas.comparar_pendientes(tareas, entorno, 1, minutos), [])
                self.assertEqual(pruebas.pendientes(), faltan)

    def test_sin_sus_rom_se_queda_pendiente(self):
        with contextlib.redirect_stdout(io.StringIO()) as salida:
            self.assertEqual(pruebas.comparar_pendientes(self.tareas("dos", "dos"), {"MAME_EXE": "mame.exe"}, 1, 5), [])
        self.assertIn("dos se queda pendiente: no se dieron sus ROM", salida.getvalue())


if __name__ == "__main__":
    unittest.main()
