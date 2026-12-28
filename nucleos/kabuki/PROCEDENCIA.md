# Kabuki: procedencia

El descifrado del Z80 con programa cifrado de Capcom. Lo llevan las placas CPS1 con QSound. Se agregó el 28 de diciembre de 2026.

## De dónde sale

`kabuki.c` y `kabuki.h` son un **port a C** de `src/mame/capcom/kabuki.cpp` de MAME 0.289 (etiqueta `mame0289`):

| Archivo de MAME | SHA-1 |
|---|---|
| `kabuki.cpp` | `f22928dbf8e0e97b6e7d112919331d4cccdbef00` |
| `kabuki.h` | `e63c337281ff13de36546b19365de1b5cb020751` |

Antes se buscó un núcleo con licencia MIT y no se encontró ninguno.

**Cambios:** las dos funciones que cambian bits por parejas son una sola, que recorre las parejas, y la clave va en una estructura.

## Licencia

**BSD-3-Clause**, de Nicola Salmoria. El aviso completo está en la cabecera de `kabuki.c` y **no se puede quitar** (`test_kabuki.py` lo
comprueba). El resto de arcade-recomp es MIT.

## Lo que pone la placa

- **La clave de cada juego.**
- **Los dos programas:** el Z80 lee de `codigo` los códigos de instrucción y de `datos` lo demás, también los operandos.

## Pruebas

```powershell
python -m unittest discover -s nucleos/kabuki -p "test_*.py"
```

- **`test_kabuki.c`:** con una clave y unos datos inventados, el hash es el de lo que da MAME, y se puede descifrar encima de lo cifrado.
- **`cmp_kabuki.cpp`** (con `MAME_SRC`, la carpeta con `kabuki.cpp`): compila el código original y compara 40 claves al azar sobre 32 KiB. 28 de
  diciembre de 2026: **0 bytes distintos**.
