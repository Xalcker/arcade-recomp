# Estado de tmnt2

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py tmnt2 --clones todos --carpeta juegos --mame C:\ruta\a\mame.exe` (7 sets: el padre `tmnt2` y 6 clones: `tmht22pe`, `tmht24pe`, `tmnt22pu`, `tmnt24pu`, `tmnt2a`, `tmnt2o`) y `python tools/alta/validar_juego.py juegos/tmnt2 --roms C:\ruta\a\roms\tmnt2 --mame C:\ruta\a\mame.exe`: 0 errores y 1 aviso (los campos de G1 y G2 siguen por completar); los 91 archivos de ROM del disco coinciden en tamaño, CRC-32 y SHA-1 con la ficha, y la ficha coincide con MAME 0.289 en los 7 sets | 2026-12-20 | [#24](https://github.com/Xalcker/arcade-recomp/pull/24) | Los campos de G1 y G2 de la ficha siguen en `POR COMPLETAR`. Los 6 clones comparten con el padre las ROM de vídeo y sonido y solo cambian las 4 del 68000 y la EEPROM |
| G1 CPU y ROM | pendiente | | | | |
| G2 Arranque | pendiente | | | | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada y aceptada).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
