# K054321 común: procedencia

**Port a C de `k054321.cpp` de MAME 0.289**, hecho el 23 de diciembre de 2026 para X-Men.

## De dónde sale

| Archivo de aquí | Origen | Identificación en el origen |
|---|---|---|
| `k321.c` | `mamedev/mame`, `src/devices/sound/k054321.cpp` | etiqueta `mame0289`, blob `2df153aafbb26bdbfb09bb2f2eaa5532ea305312`, 4069 bytes |
| `k321.h` | `mamedev/mame`, `src/devices/sound/k054321.h` | etiqueta `mame0289`, blob `cfdf02853af49adeb304d220bff822d5521f8f0b`, 1212 bytes |

## Licencia

**BSD-3-Clause**, de Olivier Galibert (el titular que anota el encabezado; MAME no anota el año). El aviso completo está en la cabecera de `k321.c` y de `k321.h` y **no se puede quitar** (`test_k321.py` lo comprueba). El resto de arcade-recomp es MIT.

## Qué cambia respecto del original

De clase de C++ a una estructura `K321` con funciones. Los tres latches van dentro (MAME usa tres `generic_latch_8`) y la ganancia se entrega a la placa (`k321_ganancia`) en lugar de ponerla en el altavoz. El momento en que cada CPU ve lo que dejó la otra lo decide la placa.

## Quién lo usa

- **X-Men** (`juegos/xmen/`), desde su G5.

## Pruebas

```powershell
python -m unittest discover -s nucleos/k054321 -p "test_*.py"
```
