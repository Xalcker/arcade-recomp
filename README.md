# Sunset Riders (Konami, arcade 1991): recompilación estática

Recompilador estático del arcade *Sunset Riders* (set `ssriders` de MAME y sus clones) a C99 portable.

> **Estado: F2 en curso.** Hay núcleo del 68000, bus, carga de la ROM, E/S, EEPROM, watchdog, IRQ de nivel 4, la simulación de la protección y el Z80 de sonido, con pruebas. El juego arranca, corre en el intérprete y responde a las monedas (su contador de créditos sube), sin reinicios. Falta ver la imagen (F4) y el sonido (F5). No hay recompilador. Detalles en [docs/PLAN.md](docs/PLAN.md).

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

Las SingleStepTests del 68000 (`m68ktest`) necesitan los archivos de prueba de GENRecomp (`make testroms`); cómo se usan está al inicio de `tests/cpu/m68ktest.c`.

## Plan

El plan por fases, con los criterios de terminado, está en [docs/PLAN.md](docs/PLAN.md).

## Licencia

MIT. Ver [LICENSE](LICENSE). La licencia cubre el código de este repo, no el juego.
