# Sunset Riders (Konami, arcade 1991): recompilación estática

Recompilador estático del arcade *Sunset Riders* (set `ssriders` de MAME y sus clones) a C99 portable.

> **Estado: F1.** Hay núcleo del 68000 (copiado de retrorecomp), bus de la placa, carga de la ROM y pruebas. Todavía no hay recompilador ni vídeo ni sonido.

## Lo que no incluye

Este repo no trae ROMs, código generado a partir del juego ni arte del juego. Para compilarlo necesitas tus propias ROMs (set `ssriders` de MAME o un clon compatible).

## Compilar y probar

```powershell
cmake -S . -B build -G Ninja -DCMAKE_C_COMPILER=clang
cmake --build build
ctest --test-dir build
```

Para comprobar tu set (CRC-32 y SHA-1 de los cuatro archivos del programa, carga y reset):

```powershell
.\build\sscheck.exe "C:\ruta\a\tu\set\ssriders"
```

Las SingleStepTests del 68000 (`m68ktest`) necesitan los archivos de prueba de GENRecomp (`make testroms`); cómo se usan está al inicio de `tests/cpu/m68ktest.c`.

## Plan

El plan por fases, con los criterios de terminado, está en [docs/PLAN.md](docs/PLAN.md).

## Licencia

MIT. Ver [LICENSE](LICENSE). La licencia cubre el código de este repo, no el juego.
