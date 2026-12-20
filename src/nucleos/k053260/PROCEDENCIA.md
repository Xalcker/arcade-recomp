# K053260 (núcleo común): procedencia

`k260.c` y `k260.h` son una **copia, sin cambios**, del núcleo común del K053260 de [`Xalcker/arcade-recomp`](https://github.com/Xalcker/arcade-recomp) (`nucleos/k053260/`). Sustituyen desde aquí a `ss_k053260.c` y `ss_k053260.h`, de los que ese núcleo salió.

| Archivo | Origen | Identificación |
|---|---|---|
| `k260.c` | `arcade-recomp`, `nucleos/k053260/k260.c` | commit `c933d4049cf594eda045ffa759d4d80f42fb3de0` (llegó a `main` con `7b4004a34cec8cffd5174646d40244a0066ff109`), blob `218c9b2aae5bb964f52b8340b817719858a2f73c` |
| `k260.h` | `arcade-recomp`, `nucleos/k053260/k260.h` | el mismo commit, blob `f07587157b1e80729c214df6ab79ba71bc934e38` |

Para comprobarlo contra una copia de `arcade-recomp`: `git hash-object src/nucleos/k053260/k260.c src/nucleos/k053260/k260.h` tiene que dar esos dos blobs.

## De dónde sale el código

Es un port a C de `k053260.cpp` de MAME 0.289 (`src/devices/sound/k053260.cpp`, etiqueta `mame0289`), de Ernesto Corvi y Alex W. Jackson, **BSD-3-Clause**; su aviso completo está en la cabecera de los dos archivos y no se puede quitar. El resto de este repo es MIT. El port lo escribió Sunset (`ss_k053260.c`, commit `72e62165d0d8fee3b0d56729604ce223b6eeac6b` de este repo); `arcade-recomp` lo convirtió en núcleo común cambiando solo que la ROM de muestras es un parámetro (`rom_tam`) y que la dirección es de 21 bits.

## Cómo lo usa Sunset

- `SS_KMUESTRAS_TAM` (1 MB, en `ss.h`) es el tamaño de la ROM de muestras `064e06.1d`, que se pasa a `k260_muestra` y a `k260_leer_rom`.
- La estructura `K260` es la misma que la de `ss_k053260.h`, así que el estado guardado no cambia.
- Los latches con el 68000 y el temporizador del NMI siguen en `ss_sonido.c`.

## Si cambia el núcleo común

Se vuelve a copiar a mano, se anota aquí el commit y los blobs nuevos y se corren las pruebas (`ctest`). El volcado por cuadro y el audio de `ssrun` con las ROM tienen que seguir iguales.
