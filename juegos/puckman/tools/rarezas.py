"""Lo que un set de Pac-Man carga distinto (placas/namco-pacman/tools/regiones.py), medido en MAME: en `pacmansp`, el chip de los gráficos
lleva al revés los dos bloques de en medio."""
RAREZAS = {
    "pacmansp": {"trozos": {"2.bin": ((0x0000, 0x800, 0x0000), (0x1000, 0x800, 0x0800), (0x0800, 0x800, 0x1000), (0x1800, 0x800, 0x1800))}},
}
