# K054539 común: procedencia

**Port a C de `k054539.cpp` de MAME 0.289**, hecho el 23 de diciembre de 2026 para X-Men. Antes de escribirlo se buscó un núcleo MIT y no apareció ninguno.

## De dónde sale

| Archivo de aquí | Origen | Identificación en el origen |
|---|---|---|
| `k539.c` | `mamedev/mame`, `src/devices/sound/k054539.cpp` | etiqueta `mame0289`, blob `1cfa89f24d53d7e3ea192c7065182d4477c38e29`, 13 270 bytes |
| `k539.h` | `mamedev/mame`, `src/devices/sound/k054539.h` | etiqueta `mame0289`, blob `c1a73c26679c2acdaa6ab1f3ab09a6ad0b1cb808`, 2883 bytes |

## Licencia

**BSD-3-Clause**, de Olivier Galibert (el titular que anota el encabezado; MAME no anota el año). El aviso completo está en la cabecera de `k539.c` y de `k539.h` y **no se puede quitar** (`test_k539.py` lo comprueba). El resto de arcade-recomp es MIT; los otros ports con aviso BSD-3-Clause son el K053260, el K054321 y el YM2151 (de ymfm).

## Qué cambia respecto del original

1. De clase de C++ a una estructura `K539` con funciones, sin la maquinaria de MAME (flujo de sonido, temporizadores, guardado de estado).
2. La ROM de muestras es un parámetro (`rom`, `rom_tam`). Con un tamaño potencia de 2 la ROM se repite en los 16 MB que direcciona el chip; si no, fuera de ella vale 0. **No se comprobó qué hace MAME fuera de la región.**
3. La RAM de reverberación se lee y escribe como muestras little-endian, sin depender del orden de bytes del equipo.
4. Las marcas de configuración quedan fijas en las que deja `init_chip`: la posición escrita entra al pulsar la tecla (`UPDATE_AT_KEYON`) y la reverberación está activa. No hay ganancia por canal (`set_gain`), que X-Men no usa.

## Qué queda fuera

- El temporizador (registro `0x227` y bit 5 de `0x22F`): en X-Men MAME no conecta su salida a ninguna línea.
- El aviso del panorama de la entrada analógica (`0x13F`).

Un juego que los use tiene que añadirlos aquí.

## Quién lo usa

- **X-Men** (`juegos/xmen/`), desde su G5.

## Pruebas

```powershell
python -m unittest discover -s nucleos/k054539 -p "test_*.py"
```
