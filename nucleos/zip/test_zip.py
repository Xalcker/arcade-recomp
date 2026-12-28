"""Comprueba nucleos/zip contra zlib y zipfile: cada forma de comprimir, los zips que no se leen y los dañados.

    python -m unittest discover -s nucleos/zip -p "test_*.py"

Si el compilador trae AddressSanitizer se usa, para que un acceso fuera de sitio no pase inadvertido.
"""
import concurrent.futures
import io
import os
import random
import re
import shutil
import struct
import subprocess
import tempfile
import unittest
import zipfile
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
CRC32 = os.path.join(os.path.dirname(AQUI), "crc32")


def deflate(datos, nivel=9, estrategia=zlib.Z_DEFAULT_STRATEGY):
    c = zlib.compressobj(nivel, zlib.DEFLATED, -15, 9, estrategia)
    return c.compress(datos) + c.flush()


def armar_zip(archivos, comentario=b""):
    """Un zip con [(nombre, datos, bytes ya comprimidos, método, banderas)]: zipfile no deja elegir cómo se comprime ni equivocarse."""
    cuerpo, indice = b"", b""
    for nombre, datos, comprimido, metodo, banderas in archivos:
        campos = struct.pack("<HHHHIII", banderas, metodo, 0, 0, zlib.crc32(datos), len(comprimido), len(datos))
        indice += struct.pack("<IHH", 0x02014B50, 20, 20) + campos + struct.pack("<HHHHHII", len(nombre), 0, 0, 0, 0, 0, len(cuerpo)) + nombre
        cuerpo += struct.pack("<IH", 0x04034B50, 20) + campos + struct.pack("<HH", len(nombre), 0) + nombre + comprimido
    return cuerpo + indice + struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, len(archivos), len(archivos), len(indice), len(cuerpo),
                                         len(comentario)) + comentario


def muestras():
    azar = random.Random(1)
    ruido = azar.randbytes(70000)
    # Símbolos cada vez más raros: sus códigos pasan de los 10 bits de la tabla rápida
    raros = b"".join(bytes([i]) * (1 << max(0, 15 - i)) for i in range(24))
    return {
        "vacío": b"", "un byte": b"\x80", "ceros": bytes(100000), "ruido": ruido, "de lejos": ruido[:32768] * 3, "texto": b"ROM de MAME " * 500,
        "raros": bytes(azar.sample(raros, len(raros))), "palabras": b"".join(struct.pack("<H", azar.getrandbits(5) * 77) for _ in range(40000)),
    }


class Zip(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.mkdtemp(prefix="zip_")
        cls.addClassCleanup(shutil.rmtree, cls.dir, True)
        cls.exe = os.path.join(cls.dir, "test_zip.exe")
        base = [cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-D_CRT_SECURE_NO_WARNINGS", "-I", AQUI, "-I", CRC32, "-o", cls.exe,
                os.path.join(AQUI, "test_zip.c"), os.path.join(AQUI, "zip.c"), os.path.join(CRC32, "crc32.c")]
        # En Windows, su DLL está en la carpeta del compilador y no en el PATH
        dll = subprocess.run([cc, "-print-file-name=clang_rt.asan_dynamic-x86_64.dll"], capture_output=True, text=True).stdout.strip()
        cls.entorno = dict(os.environ, PATH=os.pathsep.join([os.path.dirname(dll), os.environ["PATH"]]))
        for cls.sanitizador, mas in ((True, ["-g", "-fsanitize=address,undefined", "-fno-sanitize-recover=all"]), (False, [])):
            c = subprocess.run(base + mas, capture_output=True, text=True, errors="replace")
            if c.returncode == 0 and subprocess.run([cls.exe], capture_output=True, env=cls.entorno).returncode == 2:
                return
        raise AssertionError(c.stderr)

    def correr(self, *args, codigo=0):
        r = subprocess.run([self.exe] + [str(a) for a in args], capture_output=True, encoding="utf-8", errors="replace", env=self.entorno, timeout=600)
        self.assertEqual(r.returncode, codigo, r.stdout[-2000:] + r.stderr[-4000:])
        return r.stdout.splitlines()

    def escribir(self, nombre, datos):
        ruta = os.path.join(self.dir, nombre)
        with open(ruta, "wb") as f:
            f.write(datos)
        return ruta

    def leer(self, datos, codigo=0):
        return self.correr("leer", self.escribir("a.zip", datos), codigo=codigo)

    def test_cada_forma_de_comprimir(self):
        formas = {"tal cual": None, "bloques sin comprimir": (0,), "nivel 1": (1,), "nivel 6": (6,), "nivel 9": (9,),
                  "códigos fijos": (9, zlib.Z_FIXED), "sin repeticiones": (9, zlib.Z_HUFFMAN_ONLY), "rachas": (9, zlib.Z_RLE)}
        casos = [(m, f, d, p) for m, d in muestras().items() for f, p in formas.items()]
        salida = self.leer(armar_zip([(("%s/%s" % (m, f)).encode(), d, d if p is None else deflate(d, *p), 8 if p else 0, 0) for m, f, d, p in casos]))
        self.assertEqual(len(salida), len(casos))
        for (m, f, d, _), linea in zip(casos, salida):
            with self.subTest(muestra=m, forma=f):
                self.assertEqual(linea, "%d %08x bien" % (len(d), zlib.crc32(d)))

    def test_los_de_zipfile(self):
        """Con carpetas y comentario, y escritos sin poder volver atrás (los tamaños van detrás de los datos)."""
        class SinVolver(io.BytesIO):
            def seekable(self):
                return False

            def seek(self, *_):
                raise io.UnsupportedOperation

            def tell(self):
                raise io.UnsupportedOperation
        for archivo in (io.BytesIO(), SinVolver()):
            with zipfile.ZipFile(archivo, "w", zipfile.ZIP_DEFLATED) as z:
                z.writestr("sf2ua/", b"")
                for n, d in muestras().items():
                    z.writestr("sf2ua/ñ %s.bin" % n, d)
                z.comment = b"un comentario " * 4600
            self.assertEqual(self.leer(archivo.getvalue()), ["%d %08x bien" % (len(d), zlib.crc32(d)) for d in [b""] + list(muestras().values())])

    def test_los_que_no_se_leen(self):
        d = b"abcd" * 10
        self.assertEqual(self.leer(armar_zip([(b"a", d, d, 0, 1), (b"b", d, d, 14, 0), (b"c", d, d, 0, 0)])), [
            "40 %08x está cifrado" % zlib.crc32(d),
            "40 %08x usa una compresión que no se lee: solo deflate o sin comprimir" % zlib.crc32(d),
            "40 %08x bien" % zlib.crc32(d)])
        self.assertEqual(self.leer(b"", 1), ["no abre: no es un zip"])
        self.assertEqual(self.leer(b"x" * 70000, 1), ["no abre: no es un zip, o está cortado"])
        bueno = armar_zip([(b"a", d, d, 0, 0)])
        self.assertEqual(self.leer(bueno[:-12] + b"\xff" * 4 + bueno[-8:], 1), ["no abre: es zip64, que no se lee"])
        self.assertEqual(self.correr("leer", os.path.join(self.dir, "nada.zip"), codigo=1), ["no abre: no existe"])

    def test_dañados(self):
        """Cortado en cada byte no abre, y con un byte cambiado nunca se sale de sitio. Los que se leen enteros son los que cambian algo
        que no se mira (nombres, fechas, versiones), y ahí el CRC-32 dice que el contenido es el mismo."""
        azar = random.Random(2)
        texto = bytes(azar.choice(b"aaaabbcdefgh") for _ in range(300))
        z = armar_zip([(b"a", texto, deflate(texto), 8, 0), (b"b", texto, deflate(texto, 9, zlib.Z_FIXED), 8, 0),
                       (b"c", texto[:40], texto[:40], 0, 0), (b"d", texto[:50], deflate(texto[:50], 0), 8, 0)])
        bueno = self.escribir("bueno.zip", z)

        def maltratar(cambio):
            return self.correr("maltratar", bueno, os.path.join(self.dir, "malo_%s.zip" % cambio), cambio)
        with concurrent.futures.ThreadPoolExecutor(5) as hilos:
            cortados, *cambiados = hilos.map(maltratar, ("cortar", "01", "10", "80", "ff"))
        self.assertEqual(cortados, ["%d casos, 0 como el bueno, 0 abren" % len(z)])
        for salida in cambiados:
            casos, iguales = re.match(r"(\d+) casos, (\d+) como el bueno", salida[0]).groups()
            self.assertEqual(int(casos), len(z))
            self.assertLess(int(iguales), 200)

    def test_varios(self):
        """Se miran en orden, sin repetir, y solo hasta donde está; uno dañado se salta y se dice."""
        carpeta = os.path.join(self.dir, "varios")
        os.makedirs(carpeta)
        a, b = b"a" * 30, b"b" * 30

        def dejar(set_, *archivos):
            self.escribir(os.path.join("varios", set_ + ".zip"), armar_zip([(b"x", d, deflate(d), 8, 0) for d in archivos]))

        def buscar(d, *sets):
            linea, = self.correr("buscar", carpeta, len(d), "%08x" % zlib.crc32(d), *sets)
            return linea.replace(carpeta, "C").rstrip()
        dejar("uno", a)
        dejar("dos", a, b)
        self.assertEqual(buscar(a, "uno", "uno", "dos"), "1 1 de 2, vistos 1, abiertos 1:")
        self.assertEqual(buscar(b, "nada", "uno", "dos"), "1 1 de 3, vistos 3, abiertos 2:")
        self.assertEqual(buscar(b"c", "nada", "uno", "dos"), "0 0 de 3, vistos 3, abiertos 2:")
        # La ROM de un dispositivo está en el suyo: el que va con los demás y, si no, el de junto a la carpeta
        self.escribir("chip.zip", armar_zip([(b"d", b, deflate(b), 8, 0)]))
        self.assertEqual(buscar(b, "uno", "chip/d", "chip/otro"), "1 1 de 3, vistos 3, abiertos 2:")
        dejar("chip", b)
        self.assertEqual(buscar(b, "uno", "chip/d"), "1 1 de 3, vistos 2, abiertos 2:")
        self.escribir(os.path.join("varios", "roto.zip"), b"PK")
        self.assertEqual(buscar(a, "roto", "uno"), "1 1 de 2, vistos 2, abiertos 1: C/roto.zip no es un zip")
        # El índice lo tiene, pero sus datos no valen: vale el del otro
        with open(os.path.join(carpeta, "dos.zip"), "r+b") as f:
            f.seek(32)
            f.write(b"\xff\xff")
        self.assertEqual(buscar(a, "dos", "uno"), "1 1 de 2, vistos 2, abiertos 2: C/dos.zip está dañado")
        self.assertEqual(buscar(a, "dos"), "1 0 de 1, vistos 1, abiertos 1: C/dos.zip está dañado")


if __name__ == "__main__":
    unittest.main()
