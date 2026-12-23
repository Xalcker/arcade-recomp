# Estado de sf2hf

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/validar_juego.py juegos/sf2hf --roms <roms>/sf2hf --mame <mame 0.289>`: 0 errores; 3 sets, la ficha coincide con MAME y 84 archivos coinciden en tamaño, CRC-32 y SHA-1 | 2026-12-22 | [#42](https://github.com/Xalcker/arcade-recomp/pull/42) | |
| G1 CPU y ROM | hecha | `python -m unittest discover -s placas/cps1/tests -p "test_*.py"` con `CPS1_ROMS`, `MAME_EXE` (0.289), `MAME_ROMPATH` y `SST_M68K`: 5 pruebas, todas bien. (1) `sf2hfcheck <roms>/sf2hf --set <set> --correr 200000`: los 3 sets cargan (tamaño, CRC-32 y SHA-1 de cada archivo) y el 68000 corre 200 000 instrucciones sin detenerse y sin más excepciones que los `TRAP` del programa. (2) Con `placas/cps1/mame/volcar_regiones.lua`, en todos los sets las regiones maincpu, gfx, audiocpu y oki son idénticas byte a byte a las de MAME, las direcciones que se comportan como RAM son las mismas y 8 direcciones sin dispositivo se leen igual. (3) SingleStepTests con la cabecera de `placas/cps1/src`: 1 000 058 de 1 000 058 en el intérprete y en el camino del código generado. (4) `test_cps1.c` detecta 10 cambios hechos a propósito en el cargador y el bus | 2026-12-22 | [#43](https://github.com/Xalcker/arcade-recomp/pull/43) | |
| G2 Arranque | hecha | `python -m unittest discover -s placas/cps1/tests -p "test_*.py"` con `CPS1_ROMS`, `MAME_EXE` (0.289), `MAME_ROMPATH` y `SST_M68K`: 7 pruebas, todas bien. (1) G2.1: lo que contesta cada palabra de la E/S y dónde aparece cada botón es lo de MAME en todos los sets (`perfil_es.lua`). (2) Con `volcado_cuadros.lua` y la entrada de la ficha, sus 3 sets dan 600 cuadros iguales a MAME en RAM, RAM de vídeo, RAM sin pila, las 256 primeras lecturas y todas las escrituras de la E/S. (3) Set padre, 3600 cuadros: `oraculo.py validar` en los dos volcados y `oraculo.py comparar`: 3600 de 3600 iguales, 92 769 escrituras. (4) G2.2: `medir_irq.lua` y `sf2hfrun --medir-irq`: en 3000 IRQ, mismo PC y mismo ciclo (salvo 18 constantes: MAME anota el momento de leer el vector). (5) `test_cps1.c` detecta 13 cambios hechos a propósito en la placa | 2026-12-22 | [#44](https://github.com/Xalcker/arcade-recomp/pull/44) | |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada y aceptada).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
