"""Pruebas de qué juegos elige `tools/pruebas.py`, con los del repo.

    python -m unittest discover -s tools/alta -p "test_pruebas.py"
"""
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
        de_cps1, de_pacman = ({j for j, (placa, _) in pruebas.usos().items() if placa == p} for p in ("cps1", "namco-pacman"))
        for ruta, juegos in (
                ("docs/PLAN.md", set()),
                ("juegos/xmen/src/xmen.c", {"xmen"}),
                ("placas/cps1/src/cps1.h", de_cps1),
                ("placas/konami-tmnt2/kt2.cmake", {"tmnt2", "ssriders"}),
                ("nucleos/namco_wsg/namco_wsg.c", de_pacman | {"pengo"}),
                ("nucleos/m68k/m68k.c", de_cps1 | {"snowbros", "ssriders", "tmnt2", "xmen"}),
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
                ("nucleos/m68k/m68k.c", ["cps1", "konami-tmnt2", "snowbros", "xmen"]),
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


if __name__ == "__main__":
    unittest.main()
