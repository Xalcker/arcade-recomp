"""Pruebas de qué juegos elige `tools/pruebas.py --cambios`, con los del repo.

    python -m unittest discover -s tools/alta -p "test_pruebas.py"
"""
import os
import sys
import unittest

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
        todos = set(pruebas.usos())
        de_cps1, de_pacman = ({j for j, (placa, _) in pruebas.usos().items() if placa == p} for p in ("cps1", "namco-pacman"))
        for rutas, juegos in (
                ([], set()),
                (["README.md", "docs/LECCIONES.md", "juegos/xmen/README.md", ".claude/skills/alta-juego/SKILL.md"], set()),
                (["nucleos/z80/test_z80.py", "nucleos/z80/PROCEDENCIA.md", "placas/comun/tests/test_reparto.c", "arcade/src/a.c"], set()),
                (["tools/alta/nuevo_juego.py", "tools/alta/test_alta.py"], set()),
                (["placas/comun/plantilla_z80/driver.c", "placas/namco-pacman/plantilla/mame/irq.lua"], set()),
                (["juegos/xmen/ficha.md"], {"xmen"}),
                (["juegos/xmen/ESTADO.md", "juegos/pengo/src/pengo.h"], {"xmen", "pengo"}),
                (["juegos/no_esta/driver.c"], set()),
                (["placas/cps1/src/cps1.h"], de_cps1),
                (["placas/konami-tmnt2/kt2.cmake"], {"tmnt2", "ssriders"}),
                (["nucleos/namco_wsg/namco_wsg.c"], de_pacman | {"pengo"}),
                (["nucleos/ym3812/opl2.c"], {"snowbros"}),
                (["placas/comun/src/planificador.c"], todos),
                (["docs/ALTA-JUEGO.md", "frontal/frontal.cmake"], todos),
                (["tools/pruebas.py"], todos),
                (["tools/oraculo/oraculo.py"], todos),
                (["tools/alta/validar_juego.py"], todos),
                (["nucleos/nucleos.cmake"], todos)):
            with self.subTest(rutas=rutas):
                self.assertEqual(pruebas.afectados(rutas), juegos)

    def test_lo_que_un_nucleo_incluye_cuenta(self):
        self.assertLessEqual({"simpsons", "ddragon"}, pruebas.afectados(["nucleos/familia6809/familia6809_ops.h"]))
        self.assertIn("ffight", pruebas.afectados(["nucleos/oki_adpcm/oki_adpcm.h"]))
        self.assertIn("snowbros", pruebas.afectados(["nucleos/ym2151/opm_tablas.h"]))
        self.assertNotIn("simpsons", pruebas.afectados(["nucleos/m68k_gen/m68k_gen.c"]))

    def test_lo_corto_corre_siempre(self):
        tareas = [(n, []) for n in ("pruebas de tools/alta", "pruebas de nucleos/z80", "pruebas de frontal/tests", "pruebas de placas/comun/tests",
                                    "pruebas de placas/cps1/tests", "pruebas de juegos/xmen/tests", "compilación y ctest de xmen",
                                    "compilación y ctest de sf2")]
        self.assertEqual([n for n, _ in pruebas.de_los_juegos(tareas, {"xmen"})],
                         [n for n, _ in tareas if "cps1" not in n and "sf2" not in n])
        self.assertEqual([n for n, _ in pruebas.de_los_juegos(tareas, {"sf2"})], [n for n, _ in tareas if "xmen" not in n])


if __name__ == "__main__":
    unittest.main()
