"""Pruebas del YM2610 (nucleos/ym2610).

    python -m unittest discover -s nucleos/ym2610 -p "test_*.py"

Compilan `test_ym2610.c` con el núcleo (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan). La comparación en vivo
con ymfm solo corre si defines YMFM_DIR con las carpetas donde están sus fuentes, separadas como en PATH (ver PROCEDENCIA.md).
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
FUENTES = ("ym2610.c", "ym2610_fm.c", "ym2610_ssg.c")
# lo que dio ymfm con la secuencia de secuencia.h: cmp_ym2610 500000 2
HASH_DE_YMFM = "5f92b7c0"


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


def compilar(cc, carpeta, extra):
    exe = os.path.join(carpeta, "prueba" + (".exe" if os.name == "nt" else ""))
    subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-o", exe]
                   + [os.path.join(AQUI, n) for n in extra + FUENTES], check=True)
    return exe


class Nucleo(unittest.TestCase):
    def setUp(self):
        self.cc = compilador()
        if not self.cc:
            self.skipTest("sin compilador de C")

    def test_salida_igual_a_la_de_ymfm(self):
        with tempfile.TemporaryDirectory() as tmp:
            r = subprocess.run([compilar(self.cc, tmp, ("test_ym2610.c",))], capture_output=True, encoding="utf-8",
                               errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("hash " + HASH_DE_YMFM, r.stdout)
        self.assertIn("con sonido: 994349, 994025 y 841887", r.stdout)
        self.assertIn("ym2610: ok", r.stdout)

    def test_contra_ymfm(self):
        carpetas = [c for c in os.environ.get("YMFM_DIR", "").split(os.pathsep) if c]
        cxx = shutil.which("clang++") or shutil.which("g++")
        if not carpetas or not cxx:
            self.skipTest("define YMFM_DIR con las fuentes de ymfm")
        motores = []
        for nombre in ("ymfm_adpcm.cpp", "ymfm_opn.cpp", "ymfm_ssg.cpp"):
            donde = [c for c in carpetas if os.path.isfile(os.path.join(c, nombre))]
            self.assertTrue(donde, "no está %s en YMFM_DIR" % nombre)
            motores.append(os.path.join(donde[0], nombre))
        with tempfile.TemporaryDirectory() as tmp:
            objetos = []
            for nombre in FUENTES:
                objetos.append(os.path.join(tmp, nombre + ".o"))
                subprocess.run([self.cc, "-std=c99", "-O1", "-c", "-o", objetos[-1], os.path.join(AQUI, nombre)], check=True)
            exe = os.path.join(tmp, "cmp" + (".exe" if os.name == "nt" else ""))
            subprocess.run([cxx, "-std=c++17", "-O1", "-o", exe, "-I", AQUI] + [x for c in carpetas for x in ("-I", c)]
                           + [os.path.join(AQUI, "cmp_ym2610.cpp")] + motores + objetos, check=True)
            r = subprocess.run([exe, "500000", "2"], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("hash " + HASH_DE_YMFM, r.stdout)


class Licencia(unittest.TestCase):
    """El aviso BSD-3-Clause de ymfm tiene que seguir completo en los archivos que llevan su lógica."""

    FRAGMENTOS = (
        "BSD-3-Clause",
        "Copyright (c) 2021, Aaron Giles",
        "Redistribution and use in source and binary forms",
        "retain the above copyright notice",
        "neither the name of the copyright holder nor the names of its contributors",
        'THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"',
    )

    def test_aviso_completo(self):
        for nombre in FUENTES:
            with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
                texto = f.read()
            texto = re.sub(r"\s*\n\s*\*\s*", " ", texto).lower()    # une las líneas del comentario
            for fragmento in self.FRAGMENTOS:
                self.assertIn(fragmento.lower(), texto, "%s ya no trae «%s»" % (nombre, fragmento))


if __name__ == "__main__":
    unittest.main()
