"""Pruebas del envoltorio de estados guardados (nucleos/estado).

    python -m unittest discover -s nucleos/estado -p "test_*.py"

Compilan `test_estado.c` con `estado.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
CRC = os.path.join(os.path.dirname(AQUI), "crc32")


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


class Nucleo(unittest.TestCase):
    def test_en_c(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_estado" + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-I", CRC, "-o", exe,
                   os.path.join(AQUI, "test_estado.c"), os.path.join(AQUI, "estado.c"), os.path.join(CRC, "crc32.c")]
            subprocess.run(cmd, check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("estado: ok", r.stdout)


if __name__ == "__main__":
    unittest.main()
