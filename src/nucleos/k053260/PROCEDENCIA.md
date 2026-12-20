# K053260 (núcleo común): procedencia

`k260.c` y `k260.h` son una **copia, sin cambios**, del núcleo común del K053260 de [`Xalcker/arcade-recomp`](https://github.com/Xalcker/arcade-recomp) (`nucleos/k053260/`).

| Archivo | Origen | Identificación |
|---|---|---|
| `k260.c` | `arcade-recomp`, `nucleos/k053260/k260.c` | commit `c933d4049cf594eda045ffa759d4d80f42fb3de0` (llegó a `main` con `7b4004a34cec8cffd5174646d40244a0066ff109`), blob `218c9b2aae5bb964f52b8340b817719858a2f73c` |
| `k260.h` | `arcade-recomp`, `nucleos/k053260/k260.h` | el mismo commit, blob `f07587157b1e80729c214df6ab79ba71bc934e38` |

Para comprobarlo contra una copia de `arcade-recomp`: `git hash-object src/nucleos/k053260/k260.c src/nucleos/k053260/k260.h` tiene que dar esos dos blobs.

## De dónde sale el código

Es un port a C de `k053260.cpp` de MAME 0.289 (`src/devices/sound/k053260.cpp`, etiqueta `mame0289`), de Ernesto Corvi y Alex W. Jackson, **BSD-3-Clause**; su aviso completo está en la cabecera de los dos archivos y no se puede quitar. El resto de este repo es MIT. El port lo escribió Sunset Riders (`ss_k053260.c`); `arcade-recomp` lo convirtió en núcleo común con la ROM de muestras como parámetro, y Simpsons lo usa desde aquí en lugar de su implementación propia («según el modelo de MAME»).

## Cómo lo usa Simpsons

- **Adaptador:** `src/sound/k053260.c` y `k053260.h` conservan la API de siempre (`g_k053260`, `k053260_write`, `k053260_read`, `k053260_sample`, `k053260_reset`, `k053260_main_read` y `k053260_main_write`) y guardan lo que el núcleo deja a cada juego: los cuatro puertos con la CPU principal (`portdata`) y la ROM de muestras (`rom` y `rom_size`, 0x140000 bytes). El rearme del NMI sigue en `simpsons.c`.
- **Reinicio:** `k053260_reset` borra todo, puertos, teclas y modo incluidos, como siempre; el núcleo solo reinicia las voces (como MAME).
- **Estado guardado:** `g_k053260` cambia de estructura, así que los estados guardados viejos se rechazan (la firma pasa de `SIMPSST1` a `SIMPSST2`).
- **ROM fuera de rango:** la dirección es de 21 bits y lo que cae fuera de la ROM (0x140000, que no es potencia de 2) vale 0, como antes. La única diferencia es la lectura por el registro `0x2E` con inicio más posición desde 2 MB: antes valía 0 y ahora aplica los 21 bits (se repite, como la dirección del chip en MAME); no se espera que el juego llegue ahí, y no se comprobó.

## Si cambia el núcleo común

Se vuelve a copiar a mano, se anota aquí el commit y los blobs nuevos y se corren las pruebas. El volcado por cuadro y el audio de `simpsons-cli` con las ROM tienen que seguir iguales.
