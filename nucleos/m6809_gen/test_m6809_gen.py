"""Pruebas del recompilador del 6809 y del bucle que corre lo que genera (nucleos/m6809_placa), en las dos variantes de la CPU.

    python -m unittest discover -s nucleos/m6809_gen -p "test_*.py"

Recompila los programas inventados de nucleos/m6809, que pasan por cada instrucción con cada modo, y compara sus accesos a la memoria con
los del intérprete, que son los de MAME (nucleos/m6809/test_m6809.py). Hace falta un compilador de C. No usan ninguna ROM.
"""
import os
import re
import sys
import unittest

NUCLEOS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(NUCLEOS, "familia6809"), os.path.join(NUCLEOS, "m6809", "pruebas")]
import programa_m6809  # noqa: E402
from prueba_recompilador import Recompilador  # noqa: E402


class HD6309(Recompilador, unittest.TestCase):
    """El HD6309, con sus bancos en 4000-7FFF, que elige lo que se escribe en 3808."""
    CPU = "m6809"
    OPCIONES = ["-DM6809_ES_6309"]

    def test_cada_instruccion_recompilada_hace_lo_del_interprete(self):
        self.comparar("principal", programa_m6809.programa("principal", 0)[0])

    def funciones(self, nombre, fijo, bancos):
        """Dónde empieza cada función que salió de un programa con eso en la parte fija y lo mismo en cada banco"""
        rom = bytearray(b"\xFF" * 0x28000)
        rom[0x20000:0x20000 + len(fijo)] = fijo
        for n in range(8):
            rom[n * 0x4000:n * 0x4000 + len(bancos)] = bancos
        rom[0x27FF0:] = b"\x80\x00" * 8
        gen = self.generar(self.imagen(nombre + ".bin", rom), nombre)
        with open(os.path.join(gen, "prueba_gen.h"), encoding="utf-8") as f:
            return sorted(int(x, 16) for x in re.findall(r"f_([0-9A-F]{5})\(", f.read()))

    def test_sigue_los_bancos(self):
        """Los bancos 1 y 2, a los que se llega con STA 3808, y no los demás, que nadie pide."""
        fijo = bytes.fromhex("10CE0F00 8620 B73808 BD4000 C640 F73808 BD4000 B70FFA 20FE")  # lds / lda #20 / sta 3808 / jsr 4000 / ldb #40 / stb ...
        self.assertEqual(self.funciones("bancos", fijo, bytes.fromhex("8B0139")), [0x04000, 0x08000, 0x20000])

    def test_si_no_sabe_el_banco_prueba_en_todos(self):
        fijo = bytes.fromhex("10CE0F00 B60010 B73808 BD4000 20FE")                          # lds / lda 0010 / sta 3808 / jsr 4000 / bra *
        self.assertEqual(self.funciones("todos", fijo, bytes.fromhex("8B0139")), [n * 0x4000 for n in range(8)] + [0x20000])

    def test_sigue_las_tablas_de_saltos(self):
        """LDX #tabla / JMP [A,X] y LDX #tabla / LDX A,X / JSR ,X."""
        fijo = bytearray(0x200)
        fijo[:15] = bytes.fromhex("8E8080 AE86 AD84 8E8090 6E96 20FE")
        fijo[0x80:0x84] = bytes.fromhex("80C0 8100")
        fijo[0x90:0x94] = bytes.fromhex("8140 8180")
        for a in (0xC0, 0x100, 0x140, 0x180):
            fijo[a] = 0x39
        self.assertEqual(self.funciones("tablas", bytes(fijo), b"\xFF"), [0x20000, 0x200C0, 0x20100, 0x20140, 0x20180])

    def test_dos_corridas_escriben_lo_mismo(self):
        self.dos_corridas(programa_m6809.programa("principal", 1)[0])


class MC6809(Recompilador, unittest.TestCase):
    CPU = "m6809"

    def test_cada_instruccion_recompilada_hace_lo_del_interprete(self):
        self.comparar("sonido", programa_m6809.programa("sonido", 1)[0])


if __name__ == "__main__":
    unittest.main()
