"""Pruebas de Sunset Riders que no necesitan ni ROM ni compilador: la tabla del cargador y los archivos de la carpeta.

    python -m unittest discover -s juegos/ssriders/tests -p "test_*.py"

Las pruebas en C (test_*.c, con y sin ROM) las corre ctest desde el CMakeLists.txt del juego.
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

# Una fila de cualquiera de las tablas de C: { "nombre", tamaño, crc, "sha1" }
FILA = re.compile(r'\{\s*"([^"]+)",\s*(0x[0-9A-Fa-f]+)u?,\s*0x([0-9a-f]{8})u?,\s*"([0-9a-f]{40})"\s*\}')
PROPIAS = ("maincpu", "eeprom")     # cambian de un set a otro; el resto es común (salvo el Z80 de ssriderseaa)


def leer(*ruta):
    with open(os.path.join(JUEGO, *ruta), encoding="utf-8") as f:
        return f.read()


def filas(texto):
    return [(n, int(t, 16), c, s) for n, t, c, s in FILA.findall(texto)]


def tabla(texto, declaracion):
    """Las filas de la tabla o del archivo suelto que empieza en `declaracion` y acaba en el primer «};»."""
    return filas(texto.split(declaracion, 1)[1].split("};", 1)[0] + "}")


def cargador():
    """(sets del programa y la EEPROM en el orden del cargador, archivos comunes, programa del Z80 de ssriderseaa)."""
    carga, video = leer("src", "ss_load.c"), leer("src", "ss_video.c")
    cuerpo = carga.split("static const SetRom sets[", 1)[1].split("\n};", 1)[0]
    trozos = re.split(r'\{\s*"(ssriders[a-z]*)",', cuerpo)[1:]
    sets = {nombre: filas(resto) for nombre, resto in zip(trozos[0::2], trozos[1::2])}
    z80 = tabla(carga, "static const Archivo audio_comun = ")
    z80_eaa = tabla(carga, "static const Archivo audio_eaa = ")
    graficos = tabla(video, "static const Arch rom_tiles[2] = ") + tabla(video, "static const Arch rom_sprites[2] = ")
    muestras = tabla(carga, "static const Archivo muestras_k053260 = ")
    return sets, z80 + graficos + muestras, z80_eaa


class TablaDeSets(unittest.TestCase):
    """Las tablas del cargador son las de la ficha (la ficha es la fuente única; el cargador es C)."""

    @classmethod
    def setUpClass(cls):
        _, _, cls.ficha, errores = comun.parsear_ficha(leer("ficha.md"))
        assert not errores, errores
        cls.sets_c, cls.comunes_c, cls.z80_eaa = cargador()

    def test_los_mismos_13_sets(self):
        self.assertEqual(len(self.sets_c), 13)
        self.assertEqual(sorted(self.sets_c), sorted(self.ficha))

    def test_el_programa_y_la_eeprom_de_cada_set_son_los_de_la_ficha(self):
        for nombre, (_, roms) in self.ficha.items():
            propios = [(r.nombre, r.tam, r.crc, r.sha1) for r in roms if r.region in PROPIAS]
            self.assertEqual(len(propios), 5, nombre)
            self.assertEqual(sorted(self.sets_c[nombre]), sorted(propios), nombre)

    def test_los_archivos_comunes_son_los_de_la_ficha_en_todos_los_sets(self):
        for nombre, (_, roms) in self.ficha.items():
            comunes = [(r.nombre, r.tam, r.crc, r.sha1) for r in roms if r.region not in PROPIAS]
            esperados = self.z80_eaa + self.comunes_c[1:] if nombre == "ssriderseaa" else self.comunes_c
            self.assertEqual(sorted(comunes), sorted(esperados), nombre)

    def test_son_11_archivos_por_set_y_143_en_total(self):
        self.assertEqual(len(self.comunes_c), 6)
        self.assertEqual(sum(len(roms) for _, roms in self.ficha.values()), 143)


class Archivos(unittest.TestCase):
    def test_finales_de_linea_lf_y_solo_texto(self):
        textos = {".c", ".h", ".py", ".lua", ".md"}
        for raiz, carpetas, nombres in os.walk(JUEGO):
            carpetas[:] = [c for c in carpetas if c not in ("__pycache__", "roms")]
            for n in nombres:
                if n != "CMakeLists.txt":
                    self.assertIn(os.path.splitext(n)[1], textos, "archivo que no es de texto en juegos/ssriders: %s" % n)
                with open(os.path.join(raiz, n), "rb") as f:
                    self.assertNotIn(b"\r", f.read(), os.path.join(raiz, n))


if __name__ == "__main__":
    unittest.main()
