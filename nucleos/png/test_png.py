"""Comprueba nucleos/png leyendo con zlib (tools/oraculo) lo que escribe, con tamaños de uno y de varios bloques «stored».

    python -m unittest discover -s nucleos/png -p "test_*.py"
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(os.path.dirname(AQUI))
CRC32 = os.path.join(RAIZ, "nucleos", "crc32")
sys.path.insert(0, os.path.join(RAIZ, "tools", "oraculo"))
import oraculo  # noqa: E402

PRINCIPAL = r"""
#include <stdio.h>
#include <stdlib.h>
#include "png.h"
int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    int w = atoi(argv[1]), h = atoi(argv[2]);
    size_t n = w > 0 && h > 0 ? (size_t)w * (size_t)h * 3 : 1;
    unsigned char *d = malloc(n);
    for (size_t i = 0; i < n; i++) d[i] = (unsigned char)(i * 37 + i / 251);
    return png_escribir_rgb(argv[3], d, w, h);
}
"""


class Png(unittest.TestCase):
    def test_se_lee_lo_que_escribe(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            principal = os.path.join(d, "p.c")
            with open(principal, "w", encoding="utf-8") as f:
                f.write(PRINCIPAL)
            exe = os.path.join(d, "p.exe" if os.name == "nt" else "p")
            c = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS", "-I", AQUI, "-I", CRC32,
                                "-o", exe, principal, os.path.join(AQUI, "png.c"), os.path.join(CRC32, "crc32.c")],
                               capture_output=True, text=True)
            self.assertEqual(c.returncode, 0, c.stderr)
            # 1x1; una fila que llena justo un bloque (65535 bytes con su filtro) y otra que lo pasa; la imagen de CPS1
            for ancho, alto in ((1, 1), (3, 5), (21844, 1), (21845, 1), (384, 224)):
                with self.subTest(ancho=ancho, alto=alto):
                    ruta = os.path.join(d, "a.png")
                    subprocess.run([exe, str(ancho), str(alto), ruta], check=True)
                    datos = bytes((i * 37 + i // 251) & 0xFF for i in range(ancho * alto * 3))
                    self.assertEqual(oraculo.leer_png(ruta), (ancho, alto, datos))
            # Sin imagen que escribir, y sin carpeta donde ponerla
            self.assertEqual(subprocess.run([exe, "0", "5", os.path.join(d, "b.png")]).returncode, 1)
            self.assertEqual(subprocess.run([exe, "1", "1", os.path.join(d, "no", "c.png")]).returncode, 1)


if __name__ == "__main__":
    unittest.main()
