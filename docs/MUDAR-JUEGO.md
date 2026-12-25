# Mudar un juego o una placa

Dos trabajos que no agregan nada: mueven algo que ya funciona, y lo que hay que demostrar es que **no cambió**. El criterio es el mismo en
los dos, las mismas salidas, byte a byte, antes y después, con las mismas ROMs. Para agregar un juego, ver
[`ALTA-JUEGO.md`](ALTA-JUEGO.md).

## Llevar a `placas/` la placa de un juego

Hace falta cuando llega un segundo juego del mismo hardware (el camino C de la guía) y la placa está en `juegos/<id>/`. Es un PR aparte,
antes del alta del juego nuevo. `placas/cps1` es el ejemplo de cómo queda.

1. **Guarda las salidas de hoy,** desde `main` y con todos los sets: volcados, imágenes, audio, estados, `--comprobar` y `--describir`.
2. **Mueve con `git mv`** lo que es de la placa (`src/`, `mame/`, `tools/regiones.py`, `tools/<id>run.c`) a `placas/<placa>/`, y cambia
   el prefijo del juego por el de la placa.
3. **La placa no nombra a ningún juego.** Lo que un set tiene distinto queda en `juegos/<id>/`: los bits de `ArcadeSet.opciones`, un
   `tools/rarezas.py` o, si es mucho, un perfil que define cada juego (`placas/cps1/src/cps1_juego.h`).
4. **Escribe su `.cmake`,** que es lo que incluye cada juego: los que lo incluyen son los de la placa y no se anotan en otro sitio.
5. **Escribe su `plantilla/`,** con los archivos que pone un juego y sus `POR COMPLETAR (Gn)`, y agrega sus huecos a
   `tools/alta/nuevo_juego.py` (`VALORES`): así el alta siguiente parte de ahí.
6. **Las pruebas** toman los juegos con `chasis.juegos_en(placa, compuerta)`.
7. **Repite las salidas del punto 1 y compáralas.**

## Juntar las placas de dos juegos que ya funcionan

Así salió `placas/konami-tmnt2`, de TMNT2 y Sunset Riders.

- **El criterio es el de la mudanza:** antes de tocar nada, guarda las salidas de los dos desde `main` (volcados, imágenes, audio,
  estados y lo que imprimen los programas, con todos los sets) y compáralas byte a byte al final.
- **Primero se comparan los archivos equivalentes línea a línea.** Lo que difiere es un dato del juego (va a `kt2_juego.h` o a una
  tabla), una función que pone cada juego (su protección, sus formatos de archivo) o una diferencia de comportamiento, que se
  conserva con una opción y se anota como pendiente: juntar la placa no es el momento de cambiarla.
- **Los formatos que alguien ya guardó no cambian:** la cabecera del volcado queda por juego, y los programas, las bibliotecas, las
  opciones de CMake y las pruebas conservan su nombre. El estado guardado sí puede cambiar si el formato nuevo es mejor (lo decidió
  el usuario el 25 de diciembre de 2026): se sube su versión, para que uno viejo se rechace y diga por qué.
- **Mueve con `git mv` y edita las diferencias;** reescribir un archivo de memoria mete errores que las pruebas tardan en ver.

## Traer un juego que ya corre en su propio repo

Así entró Sunset Riders. Un juego que ya corre en su propio repo no se da de alta desde cero: se muda.

1. **Antes de mover nada, compila el repo viejo y guarda sus salidas** fuera de los dos repos: los volcados del intérprete y del
   recompilado, el audio en WAV y las capturas. Compáralas también contra MAME, para saber qué diferencias ya existían: no son
   de la mudanza y no se arreglan en ella.
2. **Trae el repo con su historial** (`git subtree add --prefix=juegos/<id> <ruta del clon> main`), en un commit sin cambios. Ese
   PR se fusiona con **commit de fusión, nunca con squash**, o el historial se pierde.
3. **Los cambios de carpetas van en un commit aparte, solo con rutas.** `git blame` sigue cada línea hasta su commit original;
   `git log --follow` se detiene en la fusión del subtree, así que para ver la historia de un archivo usa
   `git log --full-history -- <ruta vieja> <ruta nueva>`.
4. **La carpeta queda como la de cualquier juego** (`src/`, `tools/`, `tests/`, `mame/`), con `ficha.md` y `ESTADO.md`. La ficha se
   genera con la herramienta y se valida con las ROMs y con MAME.
5. **El juego compila `nucleos/` y sus copias se borran.** Antes de borrar cada una, comprueba que es idéntica
   (`git hash-object`); si no lo es, la diferencia se decide antes, en su propio cambio. Tampoco se conservan el arnés de pruebas
   duplicado, la `LICENSE` repetida ni los `.gitignore`, `.gitattributes`, `.editorconfig` y `.github/` del juego: valen los de la
   raíz. Revisa que el `.gitignore` de la raíz cubra lo que ignoraba el del juego (en Sunset, `ssplay_datos/`).
6. **La ruta por omisión de las ROMs no puede quedar dentro del repo:** si el `CMakeLists.txt` apuntaba a una carpeta junto al
   código, déjala vacía y pásala con la opción. La mudanza no copia las ROMs: si estaban en el clon viejo, ahí siguen, así que no
   lo borres sin moverlas.
7. **El juego compila sin ROMs, y `juegos/<id>/tests/` necesita al menos una prueba en Python:** las pruebas del repo corren
   `unittest discover` en cada carpeta, y desde Python 3.12 una carpeta sin ninguna prueba hace fallar el paso. La natural compara
   la tabla del cargador con `ficha.md`.
8. **Las compuertas no se heredan:** se cierran con lo que se vuelve a medir aquí. Lo que solo está anotado en el repo viejo se
   cita como tal y no cuenta como evidencia. Si una no se puede cerrar, las que dependen de ella quedan abiertas aunque ya tengan
   medidas.
9. **Al final, repite las salidas del punto 1 con el código movido y compáralas**, y corrige lo que decía que el juego vivía fuera
   (`README.md`, `docs/PLAN.md` y los `PROCEDENCIA.md` de `nucleos/`). El repo viejo se queda como está; archivarlo lo decides tú.
