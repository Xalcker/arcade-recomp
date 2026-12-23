# Remuestreador «lofi»: procedencia

El remuestreador que MAME 0.289 usa por omisión para mezclar los chips de sonido de una placa, escrito el 22 de diciembre de 2026 al empezar G5 de Street Fighter II. Lo usa la placa `placas/cps1/` para que su mezcla salga igual que la de MAME.

## De dónde sale

Es un **port a C** de `audio_resampler_lofi` (`src/emu/resampler.cpp` de MAME 0.289), hecho a través de la copia que ya tenía `Xalcker/SF2Recomp` (mismo titular).

| Origen | Blob de git |
|---|---|
| `runtime/sound.c` de `Xalcker/SF2Recomp` (commit `92ae840d`) | `98e44a9cf6d098ec5ef7701f52f92d0304819457` |
| `runtime/sound.h` de `Xalcker/SF2Recomp` (commit `92ae840d`) | `6ceda70946f7316fc91d2cb05a3548ceb2cf963c` |

## Licencia

**BSD-3-Clause**, de Olivier Galibert. El aviso completo está en la cabecera de `lofi.c` y **no se puede quitar** (`test_lofi.py` lo comprueba). El resto de arcade-recomp es MIT.

## Qué cambia respecto de MAME

- Es C en lugar de C++, con un lector de un anillo de floats en lugar de los flujos de MAME.
- Las expresiones en coma flotante van escritas igual, y la tabla de interpolación se calcula sin fundir multiplicación y suma, como la que MAME calcula al compilar.

## Cómo está comprobado

- `test_lofi.c`: retraso, suma, ganancia, señales constantes hacia arriba y hacia abajo y una rampa.
- Con las ROM, contra MAME 0.289: el audio de los sets de SF2 sale muestra a muestra igual (`placas/cps1/tests/test_cps1.py`). La comparación se ha hecho en x86-64 con Windows; en otra arquitectura el compilador puede redondear distinto.

```powershell
python -m unittest discover -s nucleos/remuestreo -p "test_*.py"
```
