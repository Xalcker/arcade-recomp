"""Pruebas del circuito de vídeo de Pac-Man (nucleos/pacman_video).

    python -m unittest discover -s nucleos/pacman_video -p "test_*.py"

Compilan `test_pacman_video.c` con `pacman_video.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan).
"""
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


class Nucleo(unittest.TestCase):
    def test_en_c(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_pacman_video" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe,
                            os.path.join(AQUI, "test_pacman_video.c"), os.path.join(AQUI, "pacman_video.c")], check=True)
            r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("pacman_video: ok", r.stdout)


if __name__ == "__main__":
    unittest.main()
