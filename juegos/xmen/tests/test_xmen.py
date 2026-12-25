"""Las pruebas de X-Men: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y lo
que solo tiene este juego.

    python -m unittest discover -s juegos/xmen/tests -p "test_*.py"

Las comprobaciones en C de la placa (bus, E/S, EEPROM, IRQ, perro guardián...) están en test_xmen.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402


class XMen(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    # Sin dispositivo o de solo escritura: en todas, MAME da 0
    LECTURAS = ("040000,07fffe,105000,108000,108020,108040,10a006,10a008,10c000,114000,180000,18bffe,198000,200000,400000,800000,"
                "fffffe")
    INSTRUCCIONES = 3000000
    ARRANQUE = 1200                 # las IRQ empiezan en el fotograma 896
    CUADROS = 3000
    FOTOGRAMAS_TIEMPOS = 3000
    # Con CLR.B, el núcleo escribe 4 ciclos antes que MAME dentro de la instrucción; la duración es la misma
    CICLOS_PERRO = {0, 4}
    PARTIDAS = {
        "cuatro jugadores": (("--avanzar", "--jugadores", "4"), {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "4"}),
        "un jugador": (("--avanzar",), {"MAME_ENTRADA": "avanzar"}),
    }
    # Los datos de un nivel apuntan a la rutina de un enemigo ($01B296 en xmenua) y el análisis no lo sabe: son 7 instrucciones
    CON_TRAZA = ("xmen2pu", "xmenua")
    # MAME 0.289 pierde parte de una mezcla cuando el juego reprograma el volumen del K054321, antes del primer sonido (medido:
    # grabando hasta 15,13 s el WAV mide exacto y hasta 15,141 s le faltan 388 muestras)
    DESFASE_AUDIO = compuertas.UNA_MEZCLA - 1
    PROGRAMA = dict(ram=0x110000, pila=0x114000, desde=0x800, irqs={3: None, 5: None}, perro=0x10A000, vacio=0x114000,
                    antes=[(0x18FA01, 4)])                      # el K052109 deja pasar las IRQ

    def test_g2_las_dos_irq_se_atienden_en_cada_cuadro(self):
        self.assertRegex(self.correr(self.roms(), "--frames", 1500), r"IRQ: nivel 3 (\d{3}), nivel 5 \1;")

    def test_g4_doce_mil_fotogramas_son_los_de_mame(self):
        self.capturas_como_mame("xmen", 12000, 150)

    def test_g4_el_modo_de_prueba_es_el_de_mame(self):
        self.capturas_como_mame("xmen", 4000, 50, ("--prueba",), {"MAME_PRUEBA": "1"})      # graba las 128 celdas de la EEPROM


if __name__ == "__main__":
    unittest.main()
