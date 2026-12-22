"""Pruebas de The Simpsons que no necesitan ni ROM ni compilador: la tabla del cargador y los archivos de la carpeta.

    python -m unittest discover -s juegos/simpsons/tests -p "test_*.py"

Las pruebas en C (test_driver.c, con y sin ROM) las corre ctest desde el CMakeLists.txt del juego.
"""
import os
import re
import sys
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
JUEGO = os.path.dirname(AQUI)
RAIZ = os.path.dirname(os.path.dirname(JUEGO))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
import comun  # noqa: E402

# En romsets.def, cada archivo propio de un set: R("nombre", 0xCRC)
PROPIO = re.compile(r'R\("([^"]+)",\s*0x([0-9a-f]{8})\)')
# En romsets.c, cada archivo común: { "nombre", tamaño, 0xCRC }
COMUN = re.compile(r'\{\s*"([^"]+)",\s*(0x[0-9A-Fa-f]+),\s*0x([0-9a-f]{8})\s*\}')
PROPIAS = ("maincpu", "audiocpu", "eeprom")     # cambian de un set a otro; el resto es común
TAMANOS = (0x20000,) * 5 + (128,)               # cuatro del programa, el del Z80 y la EEPROM (romsets.h)


def leer(*ruta):
    with open(os.path.join(JUEGO, *ruta), encoding="utf-8") as f:
        return f.read()


def cargador():
    """(sets con sus seis archivos propios, archivos comunes) como (nombre, tamaño, crc)."""
    sets = {}
    for trozo in leer("src", "machine", "romsets.def").split("\nROMSET(")[1:]:
        nombre = trozo.split(",", 1)[0].strip()
        sets[nombre] = [(n, t, c) for (n, c), t in zip(PROPIO.findall(trozo), TAMANOS)]
    tabla = leer("src", "machine", "romsets.c").split("k_common[] = {", 1)[1].split("};", 1)[0]
    comunes = [(n, int(t, 16), c) for n, t, c in COMUN.findall(tabla)]
    return sets, comunes


class TablaDeSets(unittest.TestCase):
    """Las tablas del cargador son las de la ficha (la ficha es la fuente única; el cargador es C)."""

    @classmethod
    def setUpClass(cls):
        _, _, cls.ficha, errores = comun.parsear_ficha(leer("ficha.md"))
        assert not errores, errores
        cls.sets_c, cls.comunes_c = cargador()

    def test_los_mismos_9_sets(self):
        self.assertEqual(len(self.sets_c), 9)
        self.assertEqual(sorted(self.sets_c), sorted(self.ficha))

    def test_el_programa_el_z80_y_la_eeprom_de_cada_set_son_los_de_la_ficha(self):
        for nombre, (_, roms) in self.ficha.items():
            propios = [(r.nombre, r.tam, r.crc) for r in roms if r.region in PROPIAS]
            self.assertEqual(len(propios), 6, nombre)
            self.assertEqual(sorted(self.sets_c[nombre]), sorted(propios), nombre)

    def test_los_archivos_comunes_son_los_de_la_ficha_en_todos_los_sets(self):
        self.assertEqual(len(self.comunes_c), 8)
        for nombre, (_, roms) in self.ficha.items():
            comunes = [(r.nombre, r.tam, r.crc) for r in roms if r.region not in PROPIAS]
            self.assertEqual(sorted(comunes), sorted(self.comunes_c), nombre)

    def test_la_placa_carga_los_comunes_con_su_tamano_y_su_crc(self):
        """machine_load_set repite nombres, tamaños y CRC de los comunes: que no se separen de la tabla."""
        placa = leer("src", "machine", "simpsons.c")
        for nombre, tam, crc in self.comunes_c:
            fila = re.search(r'"%s",\s*(?:(0x[0-9A-Fa-f]+),\s*)?0x%s\b' % (re.escape(nombre), crc), placa)
            self.assertIsNotNone(fila, nombre)
            if fila.group(1):   # los sprites comparten el tamaño fuera de su tabla
                self.assertEqual(int(fila.group(1), 16), tam, nombre)


class Archivos(unittest.TestCase):
    def test_no_hay_capas_de_sistema_propias(self):
        """La ventana, el sonido y los mandos son de frontal/: la placa y el driver no los tienen."""
        for carpeta in ("src/platform", "src/app", "src/nucleos"):
            self.assertFalse(os.path.exists(os.path.join(JUEGO, *carpeta.split("/"))), carpeta)
        for raiz, _, archivos in os.walk(os.path.join(JUEGO, "src")):
            for a in archivos:
                if a.endswith((".c", ".h")):
                    texto = leer(os.path.relpath(os.path.join(raiz, a), JUEGO))
                    self.assertNotRegex(texto, r"#include\s*[<\"](windows\.h|SDL3?/)", a)


if __name__ == "__main__":
    unittest.main()
