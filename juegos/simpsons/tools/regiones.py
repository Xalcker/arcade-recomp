"""La tabla de sets de The Simpsons, para placas/comun/tools/sets_desde_ficha.py.

Solo la descripción de cada set: sus archivos los carga y los comprueba el cargador del juego (src/machine/romsets.def), no el
común, así que aquí no hay regiones.
"""
CABECERA = "simpsons_maquina.h"
NOMBRE = "simpsons_sets"
MAQUINA = "simpsons_maquina"
REGIONES = {}
OTROS_NOMBRES = True        # romset_locate: un archivo que cambia de nombre entre versiones vale con cualquiera de ellos

# MAME le da a este set los controles de cuatro jugadores, aunque su título dice dos. La placa le pone dos: los puertos 3 y 4 se
# leen como sin usar
JUGADORES = {"simpsons2p2": 2}
