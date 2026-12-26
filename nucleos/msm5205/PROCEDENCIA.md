# OKI MSM5205: procedencia

Una voz ADPCM sin ROM propia: la placa le pone cada nibble. Hecho el 26 de diciembre de 2026 para Double Dragon, que lleva dos.

| Archivo | Qué es | Origen |
|---|---|---|
| `msm5205.h`, `msm5205.c` | El chip: sus patas, cuándo toma el dato y lo que sale por el DAC | Escritos aquí. MIT |
| [`../oki_adpcm/`](../oki_adpcm/PROCEDENCIA.md) | La cuenta del ADPCM, que comparte con el MSM6295 | Port de MAME. BSD-3-Clause |
| `test_msm5205.c`, `test_msm5205.py` | Las pruebas | Escritas aquí. MIT |

`msm5205.cpp` de MAME 0.289 se leyó como referencia de los tiempos y del DAC. No se copió código.

## Cómo se usa

El chip divide su cristal entre 96, 64 o 48 (`MSM5205_S96`, `S64`, `S48`) y con eso hace el VCK. La placa lleva esa cuenta: cuando el VCK baja,
espera `MSM5205_TRAS_VCK` ciclos, pone el nibble con `msm5205_dato` y llama a `msm5205_tomar`. Con la pata RESET alta (`msm5205_callar`), la señal
y el paso vuelven a cero en la siguiente toma, no antes.

La salida (`msm5205_salida`) son los 10 bits altos de una señal de 12, sobre un fondo de escala de 4096, como en MAME: al máximo da la mitad.

## Lo que no hace

- El modo de 3 bits, ni el VCK puesto desde fuera. Ningún juego del repo los usa.
- El MSM6585, que es otro chip con otros tiempos.

## Pruebas

```powershell
python -m unittest discover -s nucleos/msm5205 -p "test_*.py"
```

Comprueban cada nibble desde cada paso contra la fórmula, los topes, el DAC y el silencio. Con las ROM, el audio del juego se compara con el de MAME
muestra a muestra (`juegos/ddragon/tests/test_ddragon.py`).
