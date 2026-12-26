"""Pruebas del recompilador de la CPU Konami y del bucle que corre lo que genera (nucleos/konami_placa).

    python -m unittest discover -s nucleos/konami_gen -p "test_*.py"

Recompila los programas inventados de nucleos/konami, que pasan por cada instrucción con cada modo, y compara sus accesos a la memoria con
los del intérprete, que son los de MAME (nucleos/konami/test_konami.py). Hace falta un compilador de C. No usan ninguna ROM.
"""
import os
import re
import sys
import unittest

NUCLEOS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(NUCLEOS, "familia6809"), os.path.join(NUCLEOS, "konami", "pruebas")]
import programa_konami  # noqa: E402
from prueba_recompilador import Recompilador  # noqa: E402


class Generador(Recompilador, unittest.TestCase):
    CPU = "konami"

    def test_cada_instruccion_recompilada_hace_lo_del_interprete(self):
        for semilla in (1, 2):
            with self.subTest(semilla=semilla):
                self.comparar("gen%d" % semilla, programa_konami.programa(semilla)[0])

    def test_sigue_los_bancos(self):
        """Los bancos 1 y 2, a los que se llega con SETLN, y no el 3, que nadie pide."""
        rom = bytearray(0x80000)
        fijo = bytes.fromhex("48 5F00 38 01 A907 6000 38 02 A907 6000 3A07 5FFA 60 FE")     # lds / setln #1 / jsr 6000 / setln #2 / jsr / sta 5FFA / bra
        rom[0x78000:0x78000 + len(fijo)] = fijo
        for banco in (1, 2, 3):
            rom[banco * 0x2000:banco * 0x2000 + 3] = bytes((0x14, banco, 0x8F))             # adda #banco / rts
        rom[0x7FFFE:] = b"\x80\x00"
        gen = self.generar(self.imagen("bancos.bin", rom), "bancos")
        with open(os.path.join(gen, "prueba_gen.h"), encoding="utf-8") as f:
            self.assertEqual(sorted(re.findall(r"f_([0-9A-F]{5})\(", f.read())), ["02000", "04000", "78000"])

    def test_dos_corridas_escriben_lo_mismo(self):
        self.dos_corridas(programa_konami.programa(3)[0])


if __name__ == "__main__":
    unittest.main()
