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
        [--opcion clave=valor]...
<juego> --describir
```

`CARPETA_DE_ROMS` es la del set padre, con cada clon en una subcarpeta, o la que contiene los `.zip` de MAME, merged, split o non-merged
([`arcade/README.md`](../arcade/README.md#las-rom)). Es la misma que se le da a CMake en `ARCADE_ROMS`.

Con `--describir` escribe la máquina y los sets del juego, sin ROM, y sale.

La imagen se muestra en 4:3, girada y de pie si la pantalla del juego lo estaba, como la de Pac-Man (si el juego dibuja más a lo ancho, como la pantalla ancha de Simpsons, la ventana se ensancha en la
misma medida). La memoria no volátil, los estados guardados y las opciones van a `arcade_datos/<juego>/` (en la carpeta desde la
que lo ejecutes); la memoria y los estados, un archivo por set.

`--opcion` pone una de las [opciones propias del juego](#opciones-propias-de-un-juego) al arrancar, con su valor como sale en el
menú o por su posición desde 0: `--opcion invencible=1`. Las de la memoria no volátil reinician la placa antes de empezar. También pone
los [interruptores DIP](#los-interruptores-dip), solo por esa vez: `--opcion jugadores=4`.

### Teclas

Las de fábrica son las de The Simpsons, iguales en todos los juegos y por posición física. Se cambian en el menú (**Controles**).

| | Jugador 1 | Jugador 2 | Jugador 3 | Jugador 4 |
|---|---|---|---|---|
| Movimiento (arriba, abajo, izquierda, derecha) | Flechas | R F D G | I K J L | Num8 Num5 Num4 Num6 |
| Botón 1 / botón 2 | Z / X | A / S | N / M | Num1 / Num2 |
| Botones 3 / 4 / 5 / 6 | C / Q / W / E | sin tecla | sin tecla | sin tecla |
| Start / moneda | 1 / 5 | 2 / 6 | 3 / 7 | 4 / 8 |

Un juego tiene de uno a seis botones por jugador y el menú lista solo los suyos. Los que no traen tecla de fábrica se asignan
en **Controles**.

Las del programa son fijas y no se le pueden dar a un jugador:

| Tecla | Acción |
|---|---|
| Esc | Abrir o cerrar el menú (se sale desde él, o cerrando la ventana) |
| F5 / F8 | Guardar / cargar el estado de la ranura elegida |
| F6 / Mayús+F6 | Ranura siguiente / anterior (hay diez, de la 0 a la 9) |
| Retroceso (mantener) | Rebobinar, al doble de la velocidad; alrededor de un minuto de historia |
| Tab (mantener) | Avance rápido, hasta cuatro veces la velocidad, sin sonido |
| P | Pausa |
| F3 | Reiniciar |
| F9 | Silencio |
| F11 o Alt+Enter | Pantalla completa |
| F2 | Interruptor de prueba (el menú de servicio del arcade), en los juegos que lo ofrecen |

### Menú

Pausa el juego y sirve para continuar, guardar y cargar en las diez ranuras, reiniciar, subir o bajar el volumen, poner pantalla
completa, las opciones propias del juego y sus interruptores DIP, cambiar las teclas y salir. Se mueve con las flechas (izquierda y
derecha cambian la ranura, el volumen y el jugador), Enter o Espacio aceptan y Esc vuelve.

Para cambiar una tecla: **Controles**, elige el jugador y el control, Enter, y pulsa la tecla nueva. Si otro control ya la usaba,
se intercambian.

Las teclas, el volumen y la pantalla completa se guardan en `arcade_datos/arcade.ini`, común a todos los juegos (con
`--datos carpeta`, en esa carpeta). Ahí mismo, `filtro_suave=1` suaviza la imagen al escalarla (de fábrica se ven los píxeles
nítidos).

### Opciones propias de un juego

El juego las declara y el menú común las muestra; hoy solo Simpsons tiene. Las hay de dos clases:

- Las que se aplican al momento se guardan en `arcade_datos/<juego>/opciones.ini`. Hoy ningún juego tiene de estas.
- Las que la placa lee al arrancar (los ajustes del juego, que viven en su EEPROM) se cambian en su página y se aplican juntas con
  **Guardar y reiniciar**, que reinicia la partida y borra la historia del rebobinado. **Volver** las descarta.

### Los interruptores DIP

Los que tenía la placa del arcade para el operador: la dificultad, las vidas, cuánto da cada moneda, el sonido en la atracción, la
pantalla volteada... Los tienen todos los juegos menos los que guardan sus ajustes en una EEPROM (Simpsons, Sunset Riders, TMNT2 y
X-Men) y Street Fighter Alpha, que en MAME solo trae uno que no se sabe qué hace. Están en el menú, en **Interruptores (DIP)**.

- Se eligen juntos y se aplican con **Guardar y reiniciar**, porque los juegos los leen al arrancar. **Volver** los descarta.
- Se guardan en `arcade_datos/<juego>/<set>.dip`, solo los que no están como de fábrica, y la próxima vez el juego ya arranca con ellos.
  Es un texto con una línea por interruptor (`DSWB:C0:00   # Jugadores: 4`: el banco, la máscara y los bits que lee el juego). Bórralo
  para volver a los de fábrica.
- Cargar un estado no los mueve, como no los movería apagar la máquina.
- El de prueba es **F2** en los juegos que lo tienen aparte.
- No salen los que MAME llama «Unused» o «Unknown», las ayudas de depuración que solo valen en el modo de prueba (ni ese modo en Willow y
  en `ghoulsu`, donde las encendería), ni los trucos (vidas infinitas, invulnerabilidad): aquí, por ahora, no hay trucos.

Un juego no programa nada de esto. La tabla sale de su ficha, que `tools/alta/dips.py` llena desde MAME, con los nombres en español de
`placas/comun/tools/dips_menu.py`; su driver solo dice dónde está el byte de cada banco (`interruptor`, en `arcade_juego.h`).

### Mandos

El primero es el jugador 1, y así. Cruceta o palanca izquierda, Start y Back (moneda). Los botones de juego (con los nombres de
un mando de Xbox) dependen de cuántos tenga el juego:

| Botones del juego | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Uno o dos | X o B | A o Y | | | | |
| Tres a seis | X | Y | RB | A | B | RT |

LB+RB abre y cierra el menú; en él, A acepta y B vuelve. Los botones de los mandos todavía no se pueden cambiar.

## Si jugabas con las ventanas anteriores

`ssplay` y `tmnt2play` ya no están. Sus archivos sirven aquí: copia `<set>.nv` (récords y opciones) y `<set>.sav` (estado, que
queda en la ranura 0) de `ssplay_datos/` a `arcade_datos/ssriders/`, y los de `tmnt2play_datos/` a `arcade_datos/tmnt2/`.

La ventana anterior de Simpsons guardaba junto al ejecutable. Copia a `arcade_datos/simpsons/`:

- `nvram/<set>.nv`, con el mismo nombre (récords y ajustes).

Los estados (`states/*.sst`) no sirven, ni los que guardó la ventana común antes del 26 de diciembre de 2026: el juego se rehízo y
guarda otra cosa. `simpsons.ini` tampoco se lee: las teclas de fábrica son las mismas y lo demás se vuelve a elegir.

## Cómo funciona el rebobinado

Cada cuatro cuadros se guarda una instantánea en memoria (hasta 64 MB; al llenarse se olvida lo más viejo) junto con las
entradas jugadas: el estado completo, o una versión corta, si el driver la da (hoy, ninguno). Para retroceder se carga la instantánea anterior y se repiten esas entradas, así se llega al mismo estado ya
con su imagen ([`src/rebobinado.h`](src/rebobinado.h)). Reiniciar o cargar un estado borra la historia.

## Probar

`python -m unittest discover -s frontal/tests` compila un juego de mentira (`tests/juego_prueba.c`) y lo corre con los
controladores «dummy» de SDL, sin ventana a la vista y sin ROM. Sin `SDL3_DIR` solo corre la parte que no depende de SDL (la
lógica, el menú y el rebobinado).

Para probar un juego sin tocar nada: `--cuadros N` sale tras N vueltas (una vuelta es un cuadro, salvo en el menú, la pausa, el
rebobinado y el avance rápido), `--guion ARCHIVO` sustituye los controles por líneas «desde hasta acción» (`5 8 j1_b1`,
`30 31 guardar`, `40 41 menu`, `50 51 t:Z` para una tecla física; ver [`src/logica.h`](src/logica.h)), `--sin-ritmo` corre sin
esperar y `--foto ARCHIVO.ppm` guarda lo que se ve al salir. La foto lleva arte del juego: no se versiona.
