"""Comprueba nucleos/crc32 contra zlib, con longitudes que ejercitan el tramo de ocho en ocho y el final.

    python -m unittest discover -s nucleos/crc32 -p "test_*.py"
"""
import os
import shutil
import subprocess
import tempfile
import unittest
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
PRINCIPAL = r"""
#include <stdio.h>
#include "crc32.h"
int main(void)
{
    static unsigned char d[1000];
    for (int i = 0; i < 1000; i++) d[i] = (unsigned char)(i * 37 + 11);
    for (size_t n = 0; n <= 1000; n += (n < 40 ? 1 : 97))
        printf("%u %08x\n", (unsigned)n, (unsigned)crc32_calcular(d, n));
    return 0;
}
"""


class Crc32(unittest.TestCase):
    def test_contra_zlib(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            principal = os.path.join(d, "p.c")
            with open(principal, "w", encoding="utf-8") as f:
                f.write(PRINCIPAL)
            exe = os.path.join(d, "p.exe" if os.name == "nt" else "p")
            c = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS", "-I", AQUI, "-o", exe,
                                principal, os.path.join(AQUI, "crc32.c")], capture_output=True, text=True)
            self.assertEqual(c.returncode, 0, c.stderr)
            salida = subprocess.run([exe], capture_output=True, text=True, check=True).stdout.split("\n")
        datos = bytes((i * 37 + 11) & 0xFF for i in range(1000))
        filas = [linea.split() for linea in salida if linea]
        self.assertGreater(len(filas), 40)
        for n, crc in filas:
            self.assertEqual(int(crc, 16), zlib.crc32(datos[:int(n)]), "longitud %s" % n)


if __name__ == "__main__":
    unittest.main()
