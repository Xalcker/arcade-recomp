# Estado de simpsons

The Simpsons venía terminado en su propio repo y entró al monorepo el 22 de diciembre de 2026. Las compuertas se cierran con lo que se volvió a medir aquí. Lo que solo estaba anotado en el repo anterior no cuenta como evidencia.

**La mudanza no cambió las salidas.** Con las mismas ROM y las mismas entradas, el programa sin ventana de antes (`d75fee6`) y el de aquí dan archivos idénticos byte a byte en 22 escenarios (322 archivos: volcados v1, WAV, 224 capturas, estados y EEPROM; los 9 sets, intérprete, validación, mods, ajustes, pantalla ancha, modo de prueba y guardar y cargar), el extractor de sprites (11 047 archivos) y el C generado. La ventana nueva guarda el mismo estado que el núcleo de antes manejado como lo manejaba su ventana.

| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |
|---|---|---|---|---|---|
| G0 Ficha | hecha | `python tools/alta/ficha_desde_mame.py simpsons --clones todos --carpeta juegos --mame C:\ruta\a\mame.exe` (9 sets) y `python tools/alta/validar_juego.py juegos/simpsons --roms C:\ruta\a\roms\simpsons --permitir-faltantes --mame C:\ruta\a\mame.exe`: 0 errores y 1 aviso; la ficha coincide con MAME 0.289 en los 9 sets y las ROM encontradas coinciden en tamaño, CRC-32 y SHA-1. El aviso: 3 archivos no están con su nombre (`simpsons2p2.12c.nv`, `simpsons2pa.12c.nv`, `072-113.13c`); comprobado por SHA-1 que su contenido está bajo otro nombre, así que las 126 entradas de la ficha tienen su contenido en la carpeta | 2026-12-22 | [#39](https://github.com/Xalcker/arcade-recomp/pull/39) | |
| G1 CPU y ROM | en curso | | | | |
| G2 Arranque | en curso | | | | |
| G3 Recompilación | en curso | | | | |
| G4 Vídeo | en curso | | | | |
| G5 Sonido | en curso | | | | |
| G6 Partida | en curso | | | | |
| G7 Cierre | en curso | | | | |

Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada y aceptada).
Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.
