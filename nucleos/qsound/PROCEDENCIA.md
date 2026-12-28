# QSound: procedencia

El chip de sonido DL-1425 de las placas CPS1 con QSound: 16 voces PCM y 3 ADPCM en estéreo, con eco, filtros y retardo. Se agregó el 28 de
diciembre de 2026.

## De dónde sale

`qsound.c` y `qsound.h` son un **port a C** de `src/devices/sound/qsoundhle.cpp` y `qsoundhle.h` de MAME 0.289 (etiqueta `mame0289`):

| Archivo de MAME | SHA-1 |
|---|---|
| `qsoundhle.cpp` | `ae611b32629b41fd16489b59dc79d3c2da1834ad` |
| `qsoundhle.h` | `3bd4792fd3cbd95cd074aaa702f0cbacab467f66` |

No corre el programa del DSP16: hace lo mismo que él. MAME usa esta versión en sus juegos de CPS1.

Antes se buscó un núcleo con licencia MIT y no se encontró ninguno. `ValleyBell/qsound-hle` es de los mismos autores y también BSD-3-Clause.

**Cambios:** el estado va en una estructura sin punteros, para guardarlo entero; el mapa de registros, que en MAME es una tabla de punteros, es
una función; las ROM se pasan en cada llamada, y las sumas que dan la vuelta a 32 bits se hacen sin signo.

## Licencia

**BSD-3-Clause**, de superctr y Valley Bell. El aviso completo está en la cabecera de `qsound.c` y **no se puede quitar** (`test_qsound.py` lo
comprueba). El resto de arcade-recomp es MIT.

## Lo que pone la placa

- **La ROM del DSP** (`dl-1425.bin`, 24 576 bytes, CRC-32 `d6cf5ef5`), de la que solo se usan los primeros 8 KiB. En MAME es de un
  dispositivo y viene en `qsound.zip`, no en el set del juego. No se versiona.
- **Las muestras,** con un tamaño que sea potencia de 2.
- **La hora:** 24 038 muestras por segundo, justas: es el reloj de 60 MHz entre 2496, y MAME quita los decimales. Antes de escribir el registro o leer el estado, la placa
  saca las que tocan hasta ese momento.

## Pruebas

```powershell
python -m unittest discover -s nucleos/qsound -p "test_*.py"
```

- **`test_qsound.c`:** con unas ROM inventadas y escrituras al azar, el hash de 300 000 muestras es el que da MAME; cuánto tarda en estar listo, y que una
  copia de la estructura sigue igual.
- **`cmp_qsound.cpp`** (con `MAME_SRC`, la carpeta con los dos archivos de MAME): compila el código original y lo compara muestra a muestra.
  28 de diciembre de 2026: 3 semillas de 300 000 muestras, **0 distintas**, con los dos modos de filtro y el ADPCM sonando.
