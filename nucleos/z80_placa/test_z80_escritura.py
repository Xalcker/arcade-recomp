"""El ciclo de cada escritura y de la primera lectura del Z80 (z80_escritura.h), contra la actividad del bus de las SingleStepTests.

    python -m unittest discover -s nucleos/z80_placa -p "test_*.py"

Hacen falta un compilador de C (clang, gcc o cc) y SST_Z80, la carpeta testroms/z80/v1 de las SingleStepTests; si falta algo, se salta.
"""
import gzip
import json
import os
import shutil
import subprocess
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor

AQUI = os.path.dirname(os.path.abspath(__file__))
CASOS = 25                      # de los 1000 de cada archivo: alcanzan para los CALL que saltan y los que no
PROGRAMA = """#include <stdio.h>
#include "z80_escritura.h"
int main(void)
{
    for (int b0 = 0; b0 < 256; b0++)
        for (int b1 = 0; b1 < 256; b1++) printf("%d %d %d\\n", z80_ciclo_escritura((uint8_t)b0, (uint8_t)b1, 0),
                                                z80_ciclo_escritura((uint8_t)b0, (uint8_t)b1, 1),
                                                z80_ciclo_lectura((uint8_t)b0, (uint8_t)b1));
    return 0;
}
"""


def primeros(ruta):
    """Los primeros casos de un archivo, sin descomprimirlo entero"""
    with gzip.open(ruta, "rt", encoding="utf-8") as f:
        texto = f.read(1 << 16)
    leer, casos, i = json.JSONDecoder(), [], texto.index("[") + 1
    while len(casos) < CASOS:
        while texto[i] in " \r\n\t,":
            i += 1
        try:
            caso, i = leer.raw_decode(texto, i)
        except ValueError:      # el que se quedó a medias
            break
        casos.append(caso)
    return casos


def lecturas(caso):
    """En qué ciclos T lee datos. Antes van sus códigos, que están en direcciones seguidas"""
    lee = [(t, c[0]) for t, c in enumerate(caso["cycles"]) if c[2][0] == "r" and c[2][2] == "m"]
    pc = caso["initial"]["pc"]
    while lee and lee[0][1] == pc:
        lee.pop(0)
        pc = pc + 1 & 0xFFFF
    return [t for t, _ in lee]


class Escritura(unittest.TestCase):
    def test_cada_acceso_cae_donde_en_el_chip(self):
        carpeta = os.environ.get("SST_Z80")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_Z80 con la carpeta testroms/z80/v1 de las SingleStepTests")
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            fuente, exe = os.path.join(d, "tabla.c"), os.path.join(d, "tabla" + (".exe" if os.name == "nt" else ""))
            with open(fuente, "w", encoding="utf-8", newline="\n") as f:
                f.write(PROGRAMA)
            subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-I", AQUI, "-o", exe, fuente], check=True)
            tabla = [tuple(map(int, x.split())) for x in subprocess.run([exe], capture_output=True, text=True, check=True).stdout.splitlines()]
        archivos = sorted(x for x in os.listdir(carpeta) if x.endswith(".json.gz"))
        self.assertEqual(len(archivos), 1604)
        escriben, leen, mal = 0, 0, []
        with ThreadPoolExecutor(3) as hilos:
            for nombre, casos in zip(archivos, hilos.map(lambda x: primeros(os.path.join(carpeta, x)), archivos)):
                self.assertGreaterEqual(len(casos), 10, nombre)
                codigos = [int(x, 16) for x in nombre[:-len(".json.gz")].split() if x != "__"]
                escribe = lee = False
                for caso in casos:
                    # Cada ciclo T es [dirección, dato, "rwmi"]: la petición de leer o escribir, en el segundo de su ciclo de máquina
                    veces = [t for t, c in enumerate(caso["cycles"]) if c[2][1] == "w" and c[2][2] == "m"]
                    b1 = codigos[1] if len(codigos) > 1 else 0
                    fila = tabla[codigos[0] * 256 + b1]
                    if veces != [t + 1 for t in fila[:len(veces)]]:
                        mal.append((nombre, veces))
                    datos = lecturas(caso)
                    if datos and datos[0] != fila[2] + 1:
                        mal.append((nombre, "lee", datos))
                    escribe |= bool(veces)
                    lee |= bool(datos)
                escriben += escribe
                leen += lee
        self.assertEqual(mal[:10], [])
        self.assertEqual(escriben, 24 + 2 * 192 + 3 * 36 + 14)      # con CB, con DD CB y FD CB, sin él (y con DD y FD) y con ED
        self.assertEqual(leen, 32 + 2 * 256 + 3 * 35 + 26)


if __name__ == "__main__":
    unittest.main()
