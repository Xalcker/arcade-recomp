# Sunset Riders (Konami, arcade 1991): recompilación estática

Recompilador estático del arcade *Sunset Riders* (set `ssriders` de MAME y sus clones) a C99 portable.

> **Estado: F3 (recompilación) cumplida y F4 (vídeo) dibujado, sin referencia de MAME para compararlo.** Hay núcleo del 68000, bus, carga de la ROM, E/S, EEPROM, watchdog, IRQ de nivel 4, la simulación de la protección y el Z80 de sonido, con pruebas. El juego arranca, corre en el intérprete y responde a las monedas (su contador de créditos sube). `ssrecomp` genera el C del 68000 desde tu set durante el build, y en las pruebas medidas el juego corre sin interpretar instrucciones de la ROM. Hay vídeo (F4): `ssrun --png` guarda imágenes del título, la selección de personaje y el comienzo del nivel 1. Falta el sonido (F5). Detalles en [docs/PLAN.md](docs/PLAN.md).

## Lo que no incluye

Este repo no trae ROMs, código generado a partir del juego ni arte del juego. Para compilarlo necesitas tus propias ROMs (set `ssriders` de MAME o un clon compatible).

## Compilar y probar

```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang
cmake --build build
ctest --test-dir build
```

Para comprobar tu set (CRC-32 y SHA-1 de los cuatro archivos del programa), y correr cuadros del arcade con su IRQ y su watchdog (600 cuadros por defecto, unos 10 s de juego):

```powershell
.\build\sscheck.exe "C:\ruta\a\tu\set\ssriders" 600
```

El código del 68000 se genera en el build desde la carpeta `ssriders/` del repo (o la que pongas en `SS_ROMS`). Para correr el juego con el código generado y ver cuántas instrucciones quedan en el intérprete:

```powershell
.\build\ssrun.exe "C:\ruta\a\tu\set\ssriders" --recomp --frames 1800
.\build\ssrun.exe "C:\ruta\a\tu\set\ssriders" --diff --frames 300
```

Las SingleStepTests del 68000 (`m68ktest`) necesitan los archivos de prueba de GENRecomp (`make testroms`); cómo se usan está al inicio de `tests/cpu/m68ktest.c`.

## Plan

El plan por fases, con los criterios de terminado, está en [docs/PLAN.md](docs/PLAN.md).

## Licencia

MIT. Ver [LICENSE](LICENSE). La licencia cubre el código de este repo, no el juego.
