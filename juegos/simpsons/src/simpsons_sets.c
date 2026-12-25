/*
 * Tabla de sets de simpsons. GENERADA por placas/comun/tools/sets_desde_ficha.py
 * desde juegos/simpsons/ficha.md: no la edites. Datos de MAME 0.289; no lleva ningún dato de las ROM.
 */
#include "simpsons_maquina.h"

/* Año, set, padre, máquina, jugadores, botones, opciones, fabricante, título */
static const ArcadeSet sets[] = {
    GAME_SIN_ROMS("1991", simpsons,     NULL,       simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players World, set 1)"),
    GAME_SIN_ROMS("1991", simpsons2p,   "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players World, set 1)"),
    GAME_SIN_ROMS("1991", simpsons2p2,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players World, set 2)"),
    GAME_SIN_ROMS("1991", simpsons2p3,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players World, set 3)"),
    GAME_SIN_ROMS("1991", simpsons2pa,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players Asia)"),
    GAME_SIN_ROMS("1991", simpsons2pj,  "simpsons", simpsons_maquina, 2, 2, 0, "Konami", "The Simpsons (2 Players Japan)"),
    GAME_SIN_ROMS("1991", simpsons4pa,  "simpsons", simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players Asia)"),
    GAME_SIN_ROMS("1991", simpsons4pe,  "simpsons", simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players World, set 2)"),
    GAME_SIN_ROMS("1991", simpsons4pe2, "simpsons", simpsons_maquina, 4, 2, 0, "Konami", "The Simpsons (4 Players World, set 3)"),
};

const ArcadeSets simpsons_sets = { "simpsons", sets, 9, NULL, 0 };
