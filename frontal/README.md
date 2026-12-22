# frontal: la ventana común

Lo que todos los juegos comparten para jugar: ventana, audio, teclado, mandos, estado guardado y memoria no volátil, sobre SDL3.
Cada juego pone solo su driver (`juegos/<id>/driver.c`), que cumple el contrato de [`arcade_juego.h`](arcade_juego.h). Ver el
[estándar](../docs/ESTANDAR.md).

## SDL3

Hace falta SDL 3 (3.4.22 es la versión probada). En Windows, `SDL3-devel-3.4.22-VC.zip` de las releases de `libsdl-org/SDL`,
descomprimido fuera del repo; en macOS, `brew install sdl3` (sin probar). Para decirle a CMake dónde está:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

Sin SDL3 los juegos compilan sus demás programas y la ventana no se construye.

## Cómo se juega

```
<juego> CARPETA_DE_ROMS [--set nombre] [--escala N] [--pantalla-completa] [--datos carpeta] [--interprete] [--sin-sonido]
```

La imagen se muestra en 4:3. La memoria no volátil y el estado guardado van a `arcade_datos/<juego>/` (en la carpeta desde la que
lo ejecutes), un archivo por set.

Las teclas son las de The Simpsons, iguales en todos los juegos y por posición física:

| | Jugador 1 | Jugador 2 | Jugador 3 | Jugador 4 |
|---|---|---|---|---|
| Movimiento (arriba, abajo, izquierda, derecha) | Flechas | R F D G | I K J L | Num8 Num5 Num4 Num6 |
| Botón 1 / botón 2 | Z / X | A / S | N / M | Num1 / Num2 |
| Start / moneda | 1 / 5 | 2 / 6 | 3 / 7 | 4 / 8 |

| Tecla | Acción |
|---|---|
| F5 / F8 | Guardar / cargar el estado |
| P | Pausa |
| F3 | Reiniciar |
| F9 | Silencio |
| F11 o Alt+Enter | Pantalla completa |
| Esc | Salir |

**Mandos:** el primero es el jugador 1, y así. Cruceta o palanca izquierda; X o B, botón 1; A o Y, botón 2; Start y Back (moneda).

Todavía no están el menú del juego, el remapeo, las ranuras de estado, el rebobinado ni el avance rápido.

## Si jugabas con las ventanas anteriores

`ssplay` y `tmnt2play` ya no están. Sus archivos sirven aquí: copia `<set>.nv` (récords y opciones) y `<set>.sav` (estado) de
`ssplay_datos/` a `arcade_datos/ssriders/`, y los de `tmnt2play_datos/` a `arcade_datos/tmnt2/`.

## Probar

`python -m unittest discover -s frontal/tests` compila un juego de mentira (`tests/juego_prueba.c`) y lo corre con los
controladores «dummy» de SDL, sin ventana a la vista y sin ROM. Sin `SDL3_DIR` solo corre la parte que no depende de SDL.

Para probar un juego sin tocar nada: `--cuadros N` sale tras N cuadros, `--guion ARCHIVO` sustituye los controles por líneas
«desde hasta acción» (`5 8 j1_b1`, `30 31 guardar`; ver [`src/logica.h`](src/logica.h)), `--sin-ritmo` corre sin esperar y
`--foto ARCHIVO.ppm` guarda lo que se ve al salir. La foto lleva arte del juego: no se versiona.
