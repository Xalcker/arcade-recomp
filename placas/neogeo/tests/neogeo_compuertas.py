"""Lo que las pruebas de cada compuerta (placas/comun/tests/compuertas.py) necesitan saber de la placa de Neo Geo, igual para todos sus
juegos. El tests/test_<id>.py de cada uno hereda de NeoGeo y pone lo suyo:

    class Pruebas(neogeo_compuertas.NeoGeo, unittest.TestCase):
        JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
"""
import os
import struct
import sys
import time

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "comun", "tests"))
import compuertas  # noqa: E402


def grabacion_vacia(set_, hora):
    """Una grabación de entradas de MAME (.inp) sin ninguna: la cabecera, con la hora local a la que dice que se grabó."""
    cuando = int(time.mktime(hora + (0, 0, -1)))
    return struct.pack("<8sQBBH12s32s", b"MAMEINP\0", cuando, 3, 0, 0, set_.encode(), b"MAME")


class NeoGeo(compuertas.Compuertas):
    HORA = (2026, 1, 1, 12, 0, 0)       # la del encendido en <id>run (ng_run_cargar, placas/neogeo/tools/neogeorun.c)
    # La RAM y sus orillas, la ventana de bancos, los mandos, la tarjeta que no hay, la BIOS repetida y la paleta
    LECTURAS = "100000,10fffe,1ffffe,200000,2ffffe,300000,340000,380000,800000,bffffe,c00000,c1fffe,c20000,cffffe,400000,401ffe"
    # MAME anota la lectura del vector al empezar el acceso, y aquí ya se contaron sus 4 ciclos y 2 más
    CICLOS_IRQ = {6}
    CICLOS_PERRO = {4}
    # El programa inventado: el vblank (IRQ 1) y la de encendido (IRQ 3), que se reconocen en 0x3C000C con 4 y con 1
    PROGRAMA = dict(ram=0x100000, pila=0x10F300, desde=0x200, irqs={1: [(0x3C000C, 4)], 3: [(0x3C000C, 1)]}, perro=0x300000,
                    vacio=0x360000)

    def mame(self, s, guion, carpeta, *opciones, **entorno):
        """El reloj de la placa lo pone MAME a la hora del equipo, salvo que reproduzca una grabación: aquí, una vacía con la nuestra."""
        with open(os.path.join(carpeta, "hora.inp"), "wb") as f:
            f.write(grabacion_vacia(s, self.HORA))
        super().mame(s, guion, carpeta, "-input_directory", ".", "-playback", "hora.inp", *opciones, **entorno)
