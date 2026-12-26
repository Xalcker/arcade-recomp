# OKI MSM6295 común: procedencia

Núcleo del OKI MSM6295 (cuatro voces ADPCM) de arcade-recomp, escrito el 22 de diciembre de 2026 al empezar G5 de Street Fighter II. Lo usan `sf2`, `sf2ce`, `sf2hf` y `sfzch` desde la placa `placas/cps1/`.

## De dónde sale

Es un **port a C** de `src/devices/sound/okim6295.cpp` y `okiadpcm.cpp` de MAME 0.289, hecho a través de la copia que ya tenía `Xalcker/SF2Recomp` (mismo titular).

| Origen | Blob de git |
|---|---|
| `runtime/oki6295.c` de `Xalcker/SF2Recomp` (commit `92ae840d`) | `e0708bcc9692452cd2c346ad8d9ac08ae05ee2ba` |
| `runtime/oki6295.h` de `Xalcker/SF2Recomp` (commit `92ae840d`) | `4fbf1281fdc90bd785f9be4e5dd3f341afe6878b` |

Desde el 26 de diciembre de 2026, lo que venía de `okiadpcm.cpp` está en [`nucleos/oki_adpcm`](../oki_adpcm/PROCEDENCIA.md), porque el MSM5205 hace la misma cuenta. Las muestras salen igual.

Antes de escribirlo se buscó (el 22 de diciembre de 2026) un núcleo MIT del MSM6295 y no apareció ninguno: `superctr/adpcm` (Unlicense) trae solo el códec, no el chip.

## Licencia

**BSD-3-Clause**: `okim6295.cpp` es de Mirko Buffoni y Aaron Giles; `okiadpcm.cpp`, de Andrew Gardner y Aaron Giles. Cada parte lleva su aviso completo en la cabecera (`okim6295.c` y `oki_adpcm.h`) y **no se puede quitar** (`test_okim6295.py` y `test_oki_adpcm.py` lo comprueban). El resto de arcade-recomp es MIT.

## Qué cambia respecto de MAME

- La aritmética va en enteros: MAME multiplica la señal por un volumen en coma flotante y trunca; aquí el volumen va en treintaidosavos (32, 22, 16, 11, 8, 6, 4, 3, 2 y silencio) y se divide entre 32, que da lo mismo.
- La tabla de pasos, `floor(16 × 1,1^n)`, va escrita (en `nucleos/oki_adpcm`).
- El chip no lleva reloj propio: la placa le pide cada muestra con `okim_muestra` y pone la frecuencia (pin 7).

## Cómo está comprobado

- `test_okim6295.c`, con una ROM de muestras inventada: comandos, estado, atenuaciones, mezcla de voces y saturación.
- Con las ROM, contra MAME 0.289: el audio de los sets de SF2 sale muestra a muestra igual (`placas/cps1/tests/test_cps1.py`).

```powershell
python -m unittest discover -s nucleos/okim6295 -p "test_*.py"
```
