"""Las pruebas de The Simpsons: las de cada compuerta (placas/comun/tests/compuertas.py, que dice qué variables de entorno las activan) y lo
que solo tiene este juego.

    python -m unittest discover -s juegos/simpsons/tests -p "test_*.py"

Las comprobaciones en C de la placa están en test_simpsons.c.
"""
import os
import sys
import unittest

JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(JUEGO)), "placas", "comun", "tests"))
import compuertas  # noqa: E402

CUATRO = (("--avanzar", "--jugadores", "4"), {"MAME_ENTRADA": "avanzar", "MAME_JUGADORES": "4"})
PRUEBA = (("--prueba",), {"MAME_PRUEBA": "1"})


class Simpsons(compuertas.Compuertas, unittest.TestCase):
    JUEGO = JUEGO
    # Los puertos y sus orillas, lo que solo se escribe, las dos ventanas, la RAM, el banco y la parte fija
    LECTURAS = ("000000,000800,001000,001800,001f7f,001f80,001f81,001f82,001f8f,001f90,001f91,001f92,001f93,001f94,001fa0,001fb0,001fc0,"
                "001fc2,001fc5,001fcb,001fd0,001fff,002000,003000,003fff,004000,005fff,006000,007fff,008000,00fffe")
    # Comprueba sus ROM antes de abrir la IRQ: la primera cae en el fotograma 609
    ARRANQUE = 700
    # MAME anota la lectura del vector y aquí, el final de la entrada
    CICLOS_IRQ, CICLOS_PERRO = {3}, {0}
    PARTIDAS = {"cuatro jugadores": CUATRO}
    # El programa inventado: el K052109 deja pasar la IRQ, y el K053246 y 0x1FC2, la FIRQ
    PROGRAMA = dict(ram=0x4000, pila=0x5F00, irqs={1: [(0x1D00, 0), (0x1D00, 4)], 2: [(0x1FC2, 0), (0x1FC2, 4)]}, perro=0x1FCA,
                    antes=[(0x1D00, 4), (0x1FA5, 0x10), (0x1FC2, 4)], vacio=0x1FD0)

    @compuertas.compuerta(4)
    def test_g4_la_pantalla_volteada_es_la_de_mame(self):
        """El ajuste de la EEPROM, con su suma. En MAME lo escribe el guion, antes de que el juego la lea."""
        with open(os.path.join(self.roms(), "simpsons.12c.nv"), "rb") as f:
            nv = bytearray(f.read())
        nv[0x6F] = 1
        nv[0x7E:] = sum(nv[:0x7E]).to_bytes(2, "big")
        eeprom, guion = (os.path.join(self.tmp(), n) for n in ("eeprom.nv", "volteada.lua"))
        with open(eeprom, "wb") as f:
            f.write(nv)
        with open(guion, "w", encoding="utf-8", newline="\n") as f:
            f.write("local ee = emu.item(manager.machine.devices[':eeprom'].items['0/m_data'])\n"
                    "for i, v in ipairs({ %s }) do ee:write(i - 1, v) end\ndofile([[%s]])\n"
                    % (", ".join(map(str, nv)), os.path.join(JUEGO, "mame", "captura.lua").replace(os.sep, "/")))
        opciones, entorno = CUATRO
        self.capturas_como_mame(self.juego.padre, 3000, 100, ("--nvram", eeprom) + opciones, entorno, guion=guion)

    @compuertas.compuerta(6)
    def test_g6_el_modo_de_prueba_es_el_de_mame(self):
        """Sus menús, sin una nota."""
        self.con_mame()
        self.como_mame(self.juego.padre, 5000, *PRUEBA, sonido=False)
        self.capturas_como_mame(self.juego.padre, 6000, 100, *PRUEBA)

    @compuertas.compuerta(6)
    def test_g6_cada_set_completa_el_primer_nivel(self):
        """0x4867 es el nivel: 0 el primero, con su jefe, y 1 el segundo."""
        roms = self.roms()
        for s in self.sets():
            for cuadros, nivel in (9000, 0), (18000, 1):
                with self.subTest(set=s, cuadros=cuadros):
                    ram = os.path.join(self.tmp(), "ram.bin")
                    self.sin_reinicios(self.correr(roms, "--set", s, "--frames", cuadros, *self.partida(s, "cuatro jugadores"), "--ram-final", ram))
                    with open(ram, "rb") as f:
                        self.assertEqual(f.read()[0x867], nivel)


if __name__ == "__main__":
    unittest.main()
