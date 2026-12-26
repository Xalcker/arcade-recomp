"""Pruebas del YM2151 común (nucleos/ym2151).

    python -m unittest discover -s nucleos/ym2151 -p "test_*.py"

Compilan `test_opm.c` con `opm.c` (hace falta un compilador de C: clang, gcc o cc; sin él, se saltan). La comprobación del
origen solo corre si defines SUNSET_ROOT con la raíz del repo de Sunset.
"""
import os
import re
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


def compilador():
    return shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")


class Nucleo(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = compilador()
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "test_opm" + (".exe" if os.name == "nt" else ""))
        subprocess.run([cls.cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-o", cls.exe,
                        os.path.join(AQUI, "test_opm.c"), os.path.join(AQUI, "opm.c")], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def test_salida_igual_a_la_de_ymfm(self):
        r = subprocess.run([self.exe], capture_output=True, encoding="utf-8")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("hash baf8c3c1", r.stdout)
        self.assertIn("214283 con sonido", r.stdout)
        self.assertIn("opm: ok", r.stdout)

    def test_temporizadores(self):
        exe = os.path.join(self.dir.name, "test_opm_temporizadores" + (".exe" if os.name == "nt" else ""))
        subprocess.run([self.cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-o", exe]
                       + [os.path.join(AQUI, n) for n in ("test_opm_temporizadores.c", "opm_temporizadores.c", "opm.c")],
                       check=True)
        r = subprocess.run([exe], capture_output=True, encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("opm_temporizadores: ok", r.stdout)


class UnSoloChip(unittest.TestCase):
    def test_nadie_mas_calcula_los_periodos(self):
        """Los temporizadores son de aquí: quien lea sus registros (0x10 a 0x12) está haciendo otra copia."""
        raiz = os.path.dirname(os.path.dirname(AQUI))
        vistos = set()
        for carpeta in ("juegos", "placas", "nucleos"):
            for base, _, archivos in os.walk(os.path.join(raiz, carpeta)):
                if os.path.samefile(base, AQUI):
                    continue
                for nombre in archivos:
                    if nombre.endswith((".c", ".h")) and os.path.basename(base) != "tests":
                        with open(os.path.join(base, nombre), encoding="utf-8", errors="replace") as f:
                            texto = f.read()
                        if "opm_temp_vencer(" in texto:
                            vistos.add(nombre)
                        self.assertNotRegex(texto, r"opm\.reg\[0x1[0-2]\]", os.path.join(base, nombre))
        # konami_sonido es el de TMNT2, Sunset Riders y Simpsons, y dd_audio, el de los dos Double Dragon
        self.assertEqual(vistos, {"cps1_sonido.c", "dd_audio.c", "konami_sonido.c", "xmen_sonido.c"})


class Licencia(unittest.TestCase):
    """El aviso BSD-3-Clause de ymfm tiene que seguir completo en los archivos que lo llevan."""

    FRAGMENTOS = (
        "BSD-3-Clause",
        "Copyright (c) 2021, Aaron Giles",
        "Redistribution and use in source and binary forms",
        "retain the above copyright notice",
        "neither the name of the copyright holder nor the names of its contributors",
        'THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"',
    )

    def test_aviso_completo(self):
        for nombre in ("opm.c", "opm_tablas.h", "opm_temporizadores.c"):
            with open(os.path.join(AQUI, nombre), encoding="utf-8") as f:
                texto = f.read()
            texto = re.sub(r"\s*\n\s*\*\s*", " ", texto).lower()    # une las líneas del comentario
            for fragmento in self.FRAGMENTOS:
                self.assertIn(fragmento.lower(), texto, "%s ya no trae «%s»" % (nombre, fragmento))

    def test_procedencia_anota_el_origen(self):
        with open(os.path.join(AQUI, "PROCEDENCIA.md"), encoding="utf-8") as f:
            texto = f.read()
        for dato in ("7e5c4b9137e3911952208680aed220cfb27b33fc", "0e3d1c363560f03ffb192c9b480fd4074288f98f",
                     "6e2498438c24df5ba2adf4e1c738442b3197913d", "86f05bd1082aa87d767168cbbb7f5b0130e11c7d",
                     "BSD-3-Clause", "Aaron Giles"):
            self.assertIn(dato, texto)

    def test_el_origen_existe(self):
        raiz = os.environ.get("SUNSET_ROOT")
        if not raiz or not os.path.isdir(raiz):
            self.skipTest("define SUNSET_ROOT con la raíz del repo de Sunset")
        for blob in ("7e5c4b9137e3911952208680aed220cfb27b33fc", "0e3d1c363560f03ffb192c9b480fd4074288f98f",
                     "6e2498438c24df5ba2adf4e1c738442b3197913d"):
            r = subprocess.run(["git", "-C", raiz, "cat-file", "-e", blob], capture_output=True)
            self.assertEqual(r.returncode, 0, "el blob %s no está en %s" % (blob, raiz))


if __name__ == "__main__":
    unittest.main()
