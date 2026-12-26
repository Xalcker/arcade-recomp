# El ADPCM de OKI: procedencia

La cuenta que hacen igual el MSM6295 y el MSM5205: de un nibble a la siguiente señal de 12 bits. Es una sola cabecera, `oki_adpcm.h`, que cada chip
compila dentro del suyo. Se separó de [`nucleos/okim6295`](../okim6295/PROCEDENCIA.md) el 26 de diciembre de 2026, al agregar el MSM5205 para
Double Dragon, para no tenerla dos veces.

## De dónde sale

Es la parte de `nucleos/okim6295/okim6295.c` que era un **port a C** de `src/devices/sound/okiadpcm.cpp` de MAME 0.289, con la aritmética en
enteros y la tabla `floor(16 × 1,1^n)` escrita. De dónde salió esa copia está en la procedencia del OKI MSM6295.

## Licencia

**BSD-3-Clause**, de Andrew Gardner y Aaron Giles. El aviso completo está en la cabecera y **no se puede quitar** (`test_oki_adpcm.py` lo
comprueba). El resto de arcade-recomp es MIT.

## Quién lo usa

- [`nucleos/okim6295`](../okim6295/PROCEDENCIA.md), que sigue dando las mismas muestras.
- [`nucleos/msm5205`](../msm5205/PROCEDENCIA.md).

Su prueba en C es la de esos dos chips.

```powershell
python -m unittest discover -s nucleos/oki_adpcm -p "test_*.py"
```
