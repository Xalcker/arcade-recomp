# Estado de ffight

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py ffight --clones todos --carpeta juegos --mame …` (MAME 0.289): 13 sets, 324 ROM con CRC-32 y SHA-1. `python tools/alta/validar_juego.py juegos/ffight --roms … --mame …`: la ficha coincide con MAME en los 13 sets y 323 archivos de las ROM coinciden en tamaño, CRC-32 y SHA-1; sin archivos del juego versionados; 0 errores (1 aviso: los apartados que se rellenan en G1 y G2). `python tools/pruebas.py` con las ROM y MAME definidas, sobre `main` más esta ficha: todo pasó (105 min) | 2026-12-23 | [49](https://github.com/Xalcker/arcade-recomp/pull/49) | El archivo que falta de los 324 es un PLD de `ffightjh` que MAME da sin volcado |
| G1 CPU y ROM | hecha | `python tools/pruebas.py` con las ROM, MAME y las SingleStepTests definidas, sobre el árbol de G2 (el código de G1 más los campos de la ficha de G2): todo pasó (161 min). Dentro, `placas/cps1/tests/test_cps1.py` carga cada uno de los 13 sets y corre 200 000 instrucciones sin detenerse (las únicas excepciones son TRAP, del propio programa, en `ffightjh`), y el 68000 con el bus de esta placa da 1 000 058 de 1 000 058 SingleStepTests en intérprete y recompilado; el Z80 de `nucleos/z80` pasa su conformidad. CRC-32 y SHA-1 de las ROM: los de G0. Como `placas/cps1` es común, los 81 sets de SF2 se compararon antes y después del cambio a 3000 fotogramas: ninguno cambia sus salidas | 2026-12-23 | [50](https://github.com/Xalcker/arcade-recomp/pull/50) | `juego.json` no existe en ningún juego del repo (docs/ESTANDAR.md lo pone en G1); el driver de la ventana entra en G7 |
| G2 Arranque | hecha | `python tools/pruebas.py` con las ROM y MAME 0.289, sobre el árbol de esta compuerta: todo pasó. Dentro, `placas/cps1/tests/test_cps1.py` comprueba en los 13 sets que la E/S contesta como la de MAME y que el volcado de 600 cuadros desde el arranque es igual (RAM, video, RAM del Z80 y escrituras). Corridas largas con `oraculo.py comparar`: `ffight` 3600 cuadros y `ffightj` 2800, IGUALES. `validar_juego.py --volcado`: 0 errores, 0 avisos. IRQ de video en la línea 240 (599 de 600 entradas, medido en MAME) | 2026-12-23 | [51](https://github.com/Xalcker/arcade-recomp/pull/51) | Las escrituras al latch de sonido se adelantan 4 ciclos del 68000, que es cuando las aplica MAME (sin eso, `ffightj` difería en el audio). La partida larga destapó además el bloqueo de monedas; se corrige en G6 |
| G3 Recompilación | pendiente | | | | |
| G4 Vídeo | pendiente | | | | |
| G5 Sonido | pendiente | | | | |
| G6 Partida | pendiente | | | | |
| G7 Cierre | pendiente | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
