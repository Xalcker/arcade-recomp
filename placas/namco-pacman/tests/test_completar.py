"""Pruebas de tools/completar.py sin ROM ni MAME: que no quede nada pendiente y que lo escrito a mano no se toque.

    python -m unittest discover -s placas/namco-pacman/tests -p "test_completar.py"
"""
import os
import sys
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(AQUI)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(os.path.dirname(AQUI), "tools"))
import completar  # noqa: E402
import comun  # noqa: E402
import nuevo_juego  # noqa: E402
import test_nuevo_juego as inventado  # noqa: E402

DESCRIBE = ("demo: imagen de 288x224\n  264 líneas por cuadro, vblank en la 224\n  IRQ de nivel 1 en la línea 224, hasta que el juego la reconoce\n"
            "  perro guardián de 16 cuadros\n1 sets:\n")
PILAS = "demo: IRQ atendidas: 2537; reinicios del perro guardián: 0\ndemo: pila: 4FA2-4FC0\ndemob: pila: 4F90-4FC0\n"
CABECERA = "# oraculo 1\n# region video main 4000 400\n# region ram main 4c00 400\n# region ram_sin_pila main 4c00 300\n"
PERFIL = ("set %s perfil 0 dsw1 c9 dsw2 0 rom_alta %d tramos %d vector0 %x vector1 0 a_la_vez %d reposo ffff boton1 %x boton2 0 moneda1 20 "
          "moneda2 40 credito 80 start1 2000 start2 4000 prueba 1000 mesa 8000 tableros 10 sonido 80 sprites a0 nadie bf irq 0 "
          "altavoz 1 volteo 3 corridos 3 girados 0 im %d i 3f vector fc\n")


class Completar(unittest.TestCase):
    def archivos(self):
        """La ficha y el README que nuevo_juego.py deja para un juego inventado de esta placa."""
        roms = [inventado.rom("p", b"p" * 64, "maincpu", 0), inventado.rom("g", b"g" * 64, "gfx1", 0)]
        maquinas = comun.leer_xml(inventado.xml(inventado.maquina(
            "demo", roms, chips=(("cpu", "maincpu", "Zilog Z80", "3072000"), ("audio", "namco", "Namco WSG", "96000")),
            driver="pacman/pacman.cpp")))[1]
        ficha = nuevo_juego.ficha_desde_mame.generar_ficha("0.289", maquinas, "demo")
        return ficha, nuevo_juego.esqueleto(maquinas, nuevo_juego.Informe(maquinas))["README.md"]

    def medido(self, *perfiles):
        filas = perfiles or [("demo", 0, 0, 0, 0, 0, 1)]
        return completar.lo_que_se_midio(DESCRIBE, PILAS, CABECERA, "".join(PERFIL % f for f in filas))

    def test_no_queda_nada_pendiente(self):
        ficha, readme = self.archivos()
        self.assertIn(comun.PENDIENTE, comun.parsear_ficha(ficha)[1]["Regiones del oráculo"])
        campos = comun.parsear_ficha(completar.cambiar(ficha, completar.renglones("demo", ficha, self.medido())))[1]
        self.assertEqual([c for c, _ in comun.CAMPOS if comun.PENDIENTE in campos.get(c, "")], [])
        self.assertEqual([r[0] for r in comun.regiones_de_ficha(campos["Regiones del oráculo"])], ["video", "ram", "ram_sin_pila"])
        self.assertIn("La pila anduvo entre 0x4F90 y 0x4FC0", campos["Regiones del oráculo"])
        self.assertIn("| 0x0000-0x3FFF | 0x8000 | ROM, 16 KB | nada |", campos["CPU principal"])
        self.assertIn("| 0x5080-0x509F | 0xAF00 | la de arriba que toque | registros del WSG", campos["CPU principal"])
        self.assertIn("| 0x50A0-0x50AF | 0xAF00 | la de arriba que toque | posición X", campos["CPU principal"])
        self.assertIn("IM 1, con la rutina en 0x0038", campos["CPU principal"])
        self.assertIn("mod 4", campos["Entradas"])
        self.assertNotIn(comun.PENDIENTE, completar.cambiar(readme, completar.del_readme(2, self.medido()["sets"])))

    def test_lo_escrito_a_mano_se_queda(self):
        ficha, _ = self.archivos()
        ficha = ficha.replace("- Reloj efectivo del bus: " + comun.PENDIENTE, "- Reloj efectivo del bus: lo medí yo")
        self.assertIn("- Reloj efectivo del bus: lo medí yo", completar.cambiar(ficha, completar.renglones("demo", ficha, self.medido())))

    def test_si_los_sets_no_son_iguales_se_dice_cual(self):
        ficha, _ = self.archivos()
        m = self.medido(("demo", 0, 0, 0, 0, 0, 1), ("demoa", 0, 0, 0, 0, 0, 1), ("demob", 1, 2, 0xFA78, 0, 0x1000, 2))
        campos = comun.parsear_ficha(completar.cambiar(ficha, completar.renglones("demo", ficha, m)))[1]
        self.assertIn("IM 1, con la rutina en 0x0038; IM 2, con la entrada de la tabla en 0x3FFC. La placa cambia el byte que escribe el juego: "
                      "0xFA por 0x78 en `demob`", campos["CPU principal"])
        self.assertIn("con esos 16 KB: `demob`", campos["CPU principal"])
        self.assertIn("Los chips de `demob` llevan líneas cruzadas", campos["CPU principal"])
        self.assertIn("mod 5", campos["Entradas"])

    def test_el_readme_dice_como_se_juega(self):
        for jugadores, a_la_vez, boton, dice in ((1, 0, 0, "Juega uno solo"), (2, 0, 0, "por turnos"), (2, 1, 0x2000, "dos a la vez")):
            texto = " ".join(completar.del_readme(jugadores, self.medido(("demo", 0, 0, 0, a_la_vez, boton, 1))["sets"]).values())
            self.assertIn(dice, texto)
            self.assertEqual("el botón 1" in texto, bool(boton))


if __name__ == "__main__":
    unittest.main()
