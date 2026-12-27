# Lector de .zip: procedencia

Lee los `.zip` de ROM de MAME, en sus tres formas (merged, split y non-merged), sin zlib. Hecho el 26 de diciembre de 2026.

## De dónde sale

| Parte | Origen |
|---|---|
| El inflate de `zip.c` (de `rellenar` a `inflar`) | Adaptado de `neo/src/runtime/zip.c` de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp), commit `0a98c807c5ba78daade847ee6e5a48bbf6aaeda4` (12 de octubre de 2026), blob `8adf10f1fec26e2f8c3fdf4bbe0201132c1945a6` |
| El índice, la búsqueda por CRC-32, `Zips` y las pruebas | Escritos aquí |

No es una copia sin cambios. El de retrorecomp carga el zip entero en memoria y descomprime todos sus archivos, porque un juego de Neo Geo
los usa todos. Aquí un zip merged trae decenas de clones y hacen falta unos pocos archivos, así que se lee el índice y se descomprime solo lo
que se pide. Del inflate cambian los nombres, las tablas de códigos (ya no son estáticas) y que sus límites se comprueban sin restas que
puedan dar la vuelta. El CRC-32 es el de [`nucleos/crc32`](../crc32/).

## Licencia

**MIT**, la de retrorecomp (`Copyright (c) 2026 Xalcker`, el mismo titular y la misma licencia que arcade-recomp).

## Qué lee y qué no

- **Sí:** archivos sin comprimir o con deflate, que es lo que llevan los sets de MAME, con o sin comentario y carpetas.
- **No, y lo dice:** cifrados, con otra compresión (LZMA, Zstandard...), zip64 y de más de 2 GB. Los `.7z` tampoco.

Se busca por tamaño y CRC-32, no por nombre: en los sets merged, los clones van en carpetas y algunos archivos tienen otro nombre que el de
la ficha (14 en `sf2ce.zip` de MAME 0.289). Al descomprimir se comprueba el CRC-32, y el cargador comprueba además el SHA-1.

## Pruebas

```powershell
python -m unittest discover -s nucleos/zip -p "test_*.py"
```

Contra `zlib` y `zipfile`: ocho muestras comprimidas de ocho formas, zips con carpetas y comentario, los que no se leen, y uno cortado en
cada byte y con cada byte cambiado de cuatro maneras. Con AddressSanitizer si el compilador lo trae.
