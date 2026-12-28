"""Pruebas de Kabuki (nucleos/kabuki).

    python -m unittest discover -s nucleos/kabuki -p "test_*.py"

Compilan `test_kabuki.c` con `kabuki.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan). Con variable de entorno, además:

  MAME_SRC   carpeta con kabuki.cpp de MAME 0.289: compara el port con él (hace falta clang++ o g++)
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
EXE = ".exe" if os.name == "nt" else ""
HASH = "hash e8237f74"      # el de cmp_kabuki


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def correr(orden):
    return subprocess.run(orden, capture_output=True, encoding="utf-8", errors="replace")


class Nucleo(unittest.TestCase):
    def test_descifra_como_mame(self):
        cc = compilador()
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_kabuki" + EXE)
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-o", exe, os.path.join(AQUI, "test_kabuki.c"),
                            os.path.join(AQUI, "kabuki.c")], check=True)
            r = correr([exe])
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn(HASH, r.stdout)
            self.assertIn("kabuki: ok", r.stdout)


class ContraMame(unittest.TestCase):
    def test_el_port_da_lo_mismo_que_el_original(self):
        fuentes, cc = os.environ.get("MAME_SRC"), compilador()
        cxx = shutil.which("clang++") or shutil.which("g++")
        if not fuentes or not os.path.isfile(os.path.join(fuentes, "kabuki.cpp")):
            self.skipTest("define MAME_SRC con la carpeta de kabuki.cpp")
        if not cc or not cxx:
            self.skipTest("sin compilador de C++")
        with tempfile.TemporaryDirectory() as d:
            with open(os.path.join(fuentes, "kabuki.cpp"), encoding="utf-8") as f:
                texto = re.sub(r"(?m)^#include.*$", "", f.read())
            with open(os.path.join(d, "mame_kabuki.inc"), "w", encoding="utf-8", newline="\n") as f:
                f.write(texto)
            objeto, exe = os.path.join(d, "kabuki.o"), os.path.join(d, "cmp_kabuki" + EXE)
            subprocess.run([cc, "-c", "-std=c99", "-O1", os.path.join(AQUI, "kabuki.c"), "-o", objeto], check=True)
            subprocess.run([cxx, "-std=c++17", "-O1", "-w", "-I", AQUI, "-I", d, os.path.join(AQUI, "cmp_kabuki.cpp"), objeto, "-o", exe], check=True)
            r = correr([exe])
            print(r.stdout.strip())
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn(HASH, r.stdout)


class Licencia(unittest.TestCase):
    def test_aviso_completo(self):
        with open(os.path.join(AQUI, "kabuki.c"), encoding="utf-8") as f:
            texto = re.sub(r"\s*\n\s*\*\s*", " ", f.read())
        for fragmento in ("BSD-3-Clause", "Nicola Salmoria", "Redistribution and use in source and binary forms",
                          "retain the above copyright notice", "Neither the name of the copyright holder nor the names of its contributors",
                          'THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"'):
            self.assertIn(fragmento, texto)


if __name__ == "__main__":
    unittest.main()
