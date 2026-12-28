# Estándar de juegos

> La forma (un ejecutable por juego y un programa `arcade` común) se decidió el 21 de diciembre de 2026. Sale de lo que pidió el autor:
> «que este repo sea como el MAME de los arcades, pero recompilados». Lo que ya está programado se ve en «Orden de trabajo».

## La meta

Abres un solo programa, `arcade`; cada juego es su propio ejecutable:

```
arcade           lista los juegos, revisa las ROMs, recompila lo que falte y lanza
 ├─ simpsons     ventana común + su placa + su código recompilado
 ├─ ssriders     ventana común + su placa + su código recompilado
 └─ tmnt2        ventana común + su placa + su código recompilado
```

`arcade` sin nada muestra la lista; `arcade ssriders` abre ese set directamente.

La misma ventana, el mismo menú, las mismas teclas y mandos y los mismos estados guardados en todos. Lo que los iguala es que ese
código es uno solo. Agregar un juego es agregar una carpeta que cumple este documento; quitarlo es borrarla. Cómo se agrega está en
[`ALTA-JUEGO.md`](ALTA-JUEGO.md): `tools/alta/nuevo_juego.py` crea la carpeta y `validar_juego.py` comprueba que lo cumple.

## La comparación con MAME

| En MAME | Aquí |
|---|---|
| `GAME(año, set, padre, …, fabricante, título, marcas)` | Una fila `GAME()` por set en `src/<id>_sets.c`, generada desde `ficha.md`; las funciones están en `driver.c` |
| `ROM_START` con CRC y SHA-1 | Las listas de archivos de `ficha.md`, que sigue siendo la fuente única; de ella sale también `juego.json` |
| Configuración de la máquina (CPU, chips, pantalla, sonido) | Su `ArcadeMaquina` ([`placas/comun`](../placas/comun/README.md)): chips, relojes, imagen, audio, la pantalla línea a línea, en cuál sale cada IRQ y el perro guardián. Lo que hace cada chip está en la placa, sobre `nucleos/` |
| El planificador, que corre las CPU y pide las IRQ en su línea | Uno solo para todas, [`planificador.h`](../placas/comun/src/planificador.h), que lee esa tabla. La CPU principal puede ser un 68000, un Z80, una CPU Konami o un 6809 |
| `INPUT_PORTS` | Jugadores, botones, Start y monedas de cada set |
| Marcas de «gráficos o sonido imperfectos» | Las compuertas acotadas de `ESTADO.md` |
| Un ejecutable y un `rompath` | [`arcade`](../arcade/README.md) y sus carpetas de ROM |

## Quién hace qué

| Parte | Hace |
|---|---|
| `frontal/`, la biblioteca común | La ventana con SDL3 (escala, 4:3, pantalla completa); el audio y su remuestreo; teclado y mandos, con remapeo; el menú del juego; estados por ranura y rebobinado; pausa y avance rápido; dónde se guardan EEPROM, estados y configuración; la línea de comandos y el modo sin ventana para el oráculo. Pone el `main` de cada juego |
| [`arcade/`](../arcade/README.md), el programa que abres | Lista juegos y sets a partir de los `juego.json`; busca y comprueba las ROMs; recompila; lanza |
| `juegos/<id>/` | Su placa, su cargador, su recompilador, su `driver.c` y su `juego.json` |
| `placas/<placa>/` | La placa y el cargador que comparten varios juegos (hoy, `cps1`: sf2, sf2ce, sf2hf, sfzch, ffight, megaman, mtwins, nemo, unsquad, 1941, captcomm, cawing, dynwar, ghouls, knights, kod, mercs, msword, pnickj, pokonyan, strider, varth y willow, y con sonido QSound, wof, dino, punisher, slammast y mbombrd; `konami-tmnt2`: TMNT2 y Sunset Riders; `technos-ddragon`: Double Dragon y Double Dragon II; y `namco-pacman`: Pac-Man, Ponpoko, birdiy, eyes, jumpshot, lizwiz, mrtnt, nmouse, pacplus y woodpeck). Cada juego pone su tabla de sets y lo que le sea propio; en `cps1` y `namco-pacman`, el perfil de cada set, y la placa no nombra a ninguno |
| [`placas/comun/`](../placas/comun/README.md), el chasis | La forma de describir un juego como tabla, que usan todos, y lo que toda placa con 68000 o con Z80 necesita y no es de ninguna: el cargador de sets por regiones, el planificador, el volcado del oráculo, el estado guardado y el programa sin ventana (`<id>run`). La placa solo se describe |

No se repiten núcleos ni placas, como en MAME: una CPU o un chip tiene un solo núcleo en `nucleos/`, y lo que le falte se le
agrega ahí.

La placa y el driver de un juego **no** abren ventanas, no llaman a SDL ni al sistema operativo, no definen teclas ni guardan
archivos.

## El driver

El contrato está en [`frontal/arcade_juego.h`](../frontal/arcade_juego.h). Cada juego define una estructura `arcade_juego` con:

- su tabla de sets, de donde salen su id, la máquina (tamaño de la imagen, cuadros por segundo y frecuencia del audio), los jugadores
  y los botones; y cuál es el set preparado;
- funciones para abrir las ROM, encender, reiniciar, correr un cuadro, entregar imagen y audio, guardar y cargar el estado en
  memoria y dar la memoria no volátil.

`frontal` pone el `main`, escribe los archivos y remuestrea el audio. `<id> --describir` escribe esa tabla sin abrir la ventana.
`arcade` tiene que saber lo mismo antes de que el juego exista compilado: para eso está `juego.json`, con la fila de cada set y los
archivos que pide su cargador (nombre, tamaño y CRC-32). Lo escribe `placas/comun/tools/sets_desde_ficha.py` junto con la tabla en C,
desde la misma ficha, y no se edita.

Las **opciones propias de un juego** (hoy, los ajustes de la EEPROM de Simpsons) se declaran en el contrato
como filas y páginas de valores, y las muestra el menú común; el driver no dibuja nada. Los **interruptores DIP** son iguales en todos: la
tabla va en la de sets y sale de la ficha, y `frontal` arma la página, los guarda en `<set>.dip` y reinicia; el driver solo dice dónde está
el byte de cada banco (`interruptor`). **Cuántos botones** tiene el set (de uno a
seis, en el orden de MAME) lo dice su fila: el menú lista esos y de ahí sale cómo se reparten en un mando. También son optativos la imagen de ancho
variable, el interruptor de prueba, el aviso de un fallo de la placa y una instantánea más corta que el estado para el rebobinado.
Falta en el contrato el **volcado del oráculo** sin ventana; se agrega cuando haga falta.

## Preparar y jugar

1. `arcade` lee los `juegos/*/juego.json`.
2. Busca las ROM del set y comprueba nombre, tamaño y CRC.
3. Corre CMake y Ninja en `build/juegos/<set>/`. Si nada cambió desde la última vez, no recompila; si cambió lo común, recompila eso y
   vuelve a enlazar.
4. Lanza el ejecutable y, cuando se cierra, vuelve a la lista.

- **Se prepara por set.** Los clones traen otro programa de CPU, así que su código recompilado es otro. A CMake se le dice igual en
  todos los juegos: `-DARCADE_ROMS=` (la carpeta del set padre o la que tiene los `.zip`, la misma que recibe el juego) y `-DARCADE_SET=`.
- «Volver al launcher» guarda el estado y cierra el juego; «Continuar» lo vuelve a abrir y lo carga. *Pendiente:* hoy se sale con
  «Salir» y se vuelve a la lista.
- `arcade` usa CMake, Ninja y clang ya instalados; no descarga nada.
- El código generado y los ejecutables nunca se versionan.
- Sin ROM un juego compila igual, con el intérprete, para que las pruebas corran en cualquier equipo.
- Como cada juego es su propio programa, no chocan los nombres de función que repiten varios juegos (los de los núcleos, los de su
  placa y los `f_001234` del código recompilado).

## Las carpetas

```
nucleos/          CPU y chips
placas/<placa>/   placas que comparten varios juegos (src/, tools/, tests/, mame/, plantilla/)
placas/comun/     el chasis: cargador, planificador, oráculo, estado, programa sin ventana y las pruebas de cada compuerta
frontal/          lo común a todos los juegos
arcade/           el programa que lista, recompila y lanza
juegos/<id>/
  ficha.md  ESTADO.md  README.md  CMakeLists.txt
  juego.json      lo que `arcade` necesita saber antes de compilar
  comparado.json  con qué código se comparó con MAME la última vez (lo escribe `tools/pruebas.py`)
  driver.c        el contrato con `frontal`
  src/            la placa
  tools/          el recompilador y el programa sin ventana
  tests/  mame/
```

En un juego de una placa de `placas/`, `src/` lleva solo su tabla de sets y lo que tenga distinto.

## Las ROMs

Una o varias carpetas, como el `rompath` de MAME: `<roms>/<set>/`; lo que no esté ahí se busca en la del padre. También se aceptan los
clones en `<padre>/<clon>/`.

También en `<roms>/<set>.zip`, en las tres formas de MAME: **merged** (el del padre trae los clones), **split** (cada uno trae lo suyo) y
**non-merged** (cada uno lo trae todo). Lo que no esté suelto se busca en ellos por su tamaño y su CRC-32, sin mirar el nombre
([`nucleos/zip`](../nucleos/zip/PROCEDENCIA.md)). Los `.7z` no se leen.

La ROM de un dispositivo que en MAME es un set aparte se nombra con él delante, `qsound/dl-1425.bin`, en la ficha y en la tabla. Se busca en la
carpeta o el `.zip` del dispositivo, junto a los de los juegos o dentro de la del juego.

## Orden de trabajo

Cada paso en su PR. El criterio es el de la mudanza de Sunset: con las mismas ROMs, volcados, audio y capturas idénticos antes y
después.

1. **`frontal`** y el contrato, con TMNT2 como primer juego. Parte de lo que ya tiene Simpsons (teclas y mandos), con SDL3
   detrás.
   - *Hecho (21 de diciembre de 2026):* ventana, audio, teclado, mandos, un estado guardado, memoria no volátil y pantalla
     completa; TMNT2 abre con `tmnt2`, y con las mismas entradas guarda el mismo estado que `tmnt2play`.
   - *Hecho (22 de diciembre de 2026):* el menú del juego, el remapeo de teclas, diez ranuras de estado, el rebobinado y el
     avance rápido. El contrato no cambió; en TMNT2 y en Sunset, rebobinar y volver a jugar lo mismo deja el mismo estado y la
     misma imagen que no rebobinar. El remapeo de los botones de los mandos queda pendiente.
   - *Hecho (22 de diciembre de 2026):* hasta seis botones por jugador en el contrato, el teclado, los mandos y el menú. Los tres
     juegos declaran dos y sus controles no cambian.
2. **Sunset** con el estándar. Se borran `ssplay.c` y `tmnt2play.c`.
   - *Hecho (21 de diciembre de 2026):* Sunset abre con `ssriders`, preparado por set (`SS_SET`); con las mismas entradas guarda
     el mismo estado que `ssplay`. Las dos ventanas anteriores ya no están.
3. **Simpsons** entra ya con el estándar. Se retiran `launcher_win32.c` y `platform_win32.c`.
   - *Hecho (22 de diciembre de 2026):* Simpsons abre con `simpsons`; el menú común muestra sus ajustes, sus mods y la pantalla
     ancha; con las mismas entradas guarda el mismo estado que el núcleo anterior. No pasaron a la ventana común la prueba de sonido y
     música (un programa aparte en la anterior) ni lo que era del launcher y queda para `arcade`: «Volver al launcher», la carpeta de
     ROMs, la versión, la escala y el modo de la CPU (hoy, opciones de la línea de órdenes).
   - *Rehecho (26 de diciembre de 2026):* Simpsons va sobre el chasis común, como los demás. Los mods y la pantalla ancha se quitaron: por ahora
     aquí solo hay recompilaciones.
4. **`arcade`**: la lista, las ROMs, recompilar y lanzar. Cada juego se sigue pudiendo compilar con CMake y abrir directo.
   - *Hecho (25 de diciembre de 2026):* prepara y abre los diez juegos; con las mismas entradas guardan el mismo estado que
     compilados a mano. Quedan «Volver al launcher» con «Continuar» y probarlo en macOS.
   - *Hecho (26 de diciembre de 2026):* `arcade` y los juegos leen las ROM de los `.zip` merged, split y non-merged. Los 195 sets de los
     catorce juegos quedan en memoria igual que desde los archivos sueltos.

Los programas sin ventana (`<id>run`) se quedan hasta que el ejecutable de cada juego dé sus mismos
volcados.

## Dependencia: SDL3

SDL 3.4.22 (licencia zlib). En Windows, `SDL3-devel-3.4.22-VC.zip` (17 MB), de las releases de `libsdl-org/SDL` en GitHub, guardado
fuera del repo; el build copia `SDL3.dll` junto a cada ejecutable. En macOS, `brew install sdl3`. El build no descarga nada solo: se
le dice dónde está con `SDL3_DIR`. Sin SDL3 se compila todo lo demás y las pruebas corren.

## Decisiones

| Decisión | Estado |
|---|---|
| Un ejecutable por juego y un `arcade` común que recompila y lanza | Decidida el 2026-12-21 |
| La ventana es común a todos y usa SDL | Pedida por el autor |
| No se repiten núcleos: una CPU o un chip, un solo núcleo en `nucleos/` | Pedida por el autor (2026-12-22) |
| La placa que comparten varios juegos va en `placas/<placa>/` | Propuesta |
| Lo que no es de ninguna placa (cargador, oráculo, estado y programa sin ventana) va en `placas/comun/` | Decidida el 2026-12-24 |
| La versión es SDL3, no SDL2 | Propuesta |
| Las funciones de la ventana de Simpsons pasan a ser de todos | Propuesta |
| Se prepara por set, cada uno en su carpeta | Propuesta |
| Las teclas de Simpsons para todos ([`frontal/README.md`](../frontal/README.md)) | Propuesta |
