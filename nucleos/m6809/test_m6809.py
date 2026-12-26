"""El 6809 contra MAME 0.289, acceso por acceso y ciclo por ciclo, con programas inventados que pasan por cada instrucción con cada modo
(pruebas/programa_m6809.py), en las dos variantes: el MC6809 y el HD6309 en modo emulación.

    python -m unittest discover -s nucleos/m6809 -p "test_*.py"

Hace falta un compilador de C. Sin MAME se compara con la huella de lo que MAME anotó. Con las variables de entorno MAME_EXE y DDRAGON_ROMS (la
carpeta del set ddragon, que es la máquina donde MAME corre los programas), también con el propio MAME.
"""
import concurrent.futures
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
NUCLEOS = os.path.dirname(AQUI)
PRUEBAS = os.path.join(AQUI, "pruebas")
sys.path.insert(0, PRUEBAS)
import programa_m6809  # noqa: E402

EXT = ".exe" if os.name == "nt" else ""
INCLUIR = [PRUEBAS, AQUI] + [os.path.join(NUCLEOS, n) for n in ("m6809_placa", "m68k")]         # m68k: metrica.h
OPCIONES = {"principal": ["-DM6809_ES_6309"], "sonido": []}
# SHA-256 de los accesos que anota MAME con cada parte del programa
HUELLAS = {
    ("principal", 0): "3e6b0bb305cc660ed8f1b1683821be7c15feab3e83944fe98529e6a357ed8577",
    ("principal", 1): "a0f9966ee0ce0526f1d90045172cd6106597e6d9ba284983326567af81f6c03e",
    ("principal", 2): "bc1616ae7132f38a4691d8d6b60fe8904842f25d78a5949da8de8cecb3531583",
    ("sonido", 0): "6959bd079c7185d155c1c58085df347ae44c55e34874c998653a36f40a1109b7",
    ("sonido", 1): "bbcba0063ee9139cd7d1878667266591da173c8d91ade1e4ea0efcd5a62ff680",
    ("sonido", 2): "6051ef0f85b07416a29ccc666c39d110ae842aa73f093a91f818c0fff3f870dc",
}


# LDA #, ORCC, LDA <, LDA ,X, 5,X, ,X+, n16,X, D,X, n16,PC y [,X], EXG, TFR, PSHS A, PULS A, BSR, LBSR y MUL: en qué ciclo se para cada una si su tramo
# se acaba en el primero, en el segundo... Se sacó de cuándo mira MAME si se acabó. Lo confirman el volcado de Double Dragon y, en la principal, los
# ciclos de las interrupciones de Double Dragon II (PROCEDENCIA.md)
PARADAS = {
    "principal": [
        "8611 1 2", "1A00 1 2 3", "9610 1 2 3 4", "A684 1 2 3 4", "A605 1 2 4 4 5", "A681 1 2 6 6 6 6 7", "A6890010 1 2 3 4 7 7 7 8",
        "A68B 1 2 7 7 7 7 7 8", "A68D0010 1 2 3 4 8 8 8 8 9", "A694 1 2 4 4 5 6 7", "1E12 1 2 8 8 8 8 8 8", "1F12 1 2 6 6 6 6",
        "3402 1 2 4 4 5 6", "3502 1 2 4 4 5 6",
        "8D10 1 2 5 5 5 6 7", "170010 1 2 3 7 7 7 7 8 9", "3D 1 2 11 11 11 11 11 11 11 11 11"],
    "sonido": [
        "8611 2 2", "1A00 2 2 3", "9610 1 2 3 4", "A684 1 2 3 4", "A605 1 2 3 4 5", "A681 1 2 3 6 6 6 7", "A6890010 1 2 3 4 7 7 7 8",
        "A68B 1 2 3 4 7 7 7 8", "A68D0010 1 2 3 4 8 8 8 8 9", "A694 1 2 3 4 5 6 7", "1E12 2 2 8 8 8 8 8 8", "1F12 2 2 6 6 6 6", "3402 1 2 4 4 5 6", "3502 1 2 4 4 5 6",
        "8D10 1 2 5 5 5 6 7", "170010 1 2 3 7 7 7 7 8 9", "3D 1 2 11 11 11 11 11 11 11 11 11"],
}


def ejecutar(*orden, **kw):
    return subprocess.run([str(a) for a in orden], capture_output=True, encoding="utf-8", errors="replace", timeout=600, **kw)


def separar(anotado):
    """(el ciclo de la primera marca desde el reset, los accesos)"""
    primera, accesos = anotado.split(b"\n", 1)
    return int(primera.split()[1]), accesos


class M6809(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        d = tempfile.TemporaryDirectory()
        cls.addClassCleanup(d.cleanup)
        cls.dir = d.name
        cls.exe = {}
        for maquina, opciones in OPCIONES.items():
            cls.exe[maquina] = os.path.join(cls.dir, maquina + EXT)
            orden = [cc, "-std=c99", "-O1", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS"] + opciones
            for i in INCLUIR:
                orden += ["-I", i]
            c = ejecutar(*orden, "-o", cls.exe[maquina], *(os.path.join(PRUEBAS, f) for f in ("test_m6809.c", "banco.c")),
                         os.path.join(AQUI, "m6809.c"))
            if c.returncode or ("clang" in os.path.basename(cc) and c.stderr.strip()):
                raise AssertionError(c.stderr)

    def accesos(self, maquina, parte):
        """(el programa, lo que se anota aquí)"""
        imagen, salida = (os.path.join(self.dir, "%s%d.%s" % (maquina, parte, x)) for x in ("bin", "txt"))
        with open(imagen, "wb") as f:
            f.write(programa_m6809.programa(maquina, parte)[0])
        r = ejecutar(self.exe[maquina], imagen, salida)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        with open(salida, "rb") as f:
            return imagen, f.read()

    def test_la_tabla_es_la_del_manual(self):
        """La de m6809_tabla.h y la que programa_m6809.py lleva aparte tienen los mismos códigos, nombres y modos."""
        r = ejecutar(self.exe["sonido"], "--tabla")
        nuestra = {int(c, 16): (n, m) for c, n, m in (linea.split() for linea in r.stdout.splitlines())}
        self.assertEqual(nuestra, programa_m6809.tabla())

    def test_las_paradas_al_acabarse_un_tramo(self):
        """Los ciclos que MAME gasta de golpe: si el tramo se acaba en medio, la CPU los termina."""
        for maquina, paradas in PARADAS.items():
            r = ejecutar(self.exe[maquina], "--paradas", *(p.split()[0] for p in paradas))
            self.assertEqual(r.stdout.splitlines(), paradas, maquina)

    def test_los_accesos_son_los_que_anoto_mame(self):
        self.assertEqual({p for _, p in HUELLAS}, set(range(programa_m6809.PARTES)))
        for (maquina, parte), huella in HUELLAS.items():
            with self.subTest(maquina=maquina, parte=parte):
                inicio, nuestros = separar(self.accesos(maquina, parte)[1])
                self.assertGreater(nuestros.count(b"\n"), 40000)
                self.assertEqual(hashlib.sha256(nuestros).hexdigest(), huella)
                if maquina == "sonido":                 # desde el reset; la principal, en cambio, espera a la primera NMI
                    self.assertEqual(inicio, 61)

    def test_los_accesos_son_los_de_mame(self):
        mame, roms = os.environ.get("MAME_EXE"), os.environ.get("DDRAGON_ROMS")
        if not mame or not roms:
            self.skipTest("define MAME_EXE y DDRAGON_ROMS")
        rompath = "%s;%s" % (os.path.abspath(roms), os.path.dirname(os.path.abspath(roms)))

        def en_mame(cual):
            maquina, parte = cual
            imagen, nuestros = self.accesos(maquina, parte)
            carpeta = os.path.join(self.dir, "mame%s%d" % cual)
            os.makedirs(carpeta)
            salida = os.path.join(carpeta, "accesos.txt")
            r = ejecutar(mame, "ddragon", "-rompath", rompath, "-noreadconfig", "-video", "none", "-sound", "none", "-nothrottle",
                         "-skip_gameinfo", "-autoboot_delay", "0", "-autoboot_script", os.path.join(PRUEBAS, "programa_m6809.lua"),
                         cwd=carpeta, env=dict(os.environ, SONDA=imagen, SONDA_CPU=maquina, SONDA_SALIDA=salida))
            self.assertIn("sonda: fin", r.stdout, r.stdout + r.stderr)
            with open(salida, "rb") as f:
                return separar(f.read()), separar(nuestros)

        with concurrent.futures.ThreadPoolExecutor(3) as hilos:
            for cual, (de_mame, nuestros) in zip(HUELLAS, hilos.map(en_mame, HUELLAS)):
                with self.subTest(maquina=cual[0], parte=cual[1]):
                    if cual[0] == "sonido":
                        self.assertEqual(de_mame[0], nuestros[0])
                    if de_mame[1] != nuestros[1]:
                        a, b = de_mame[1].decode().splitlines(), nuestros[1].decode().splitlines()
                        i = next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
                        self.fail("difieren desde el acceso %d: MAME %s, aquí %s" % (i, a[i:i + 4], b[i:i + 4]))


if __name__ == "__main__":
    unittest.main()
