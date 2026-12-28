---
name: alta-juego
description: Agrega un arcade nuevo al monorepo arcade-recomp con el flujo estándar (informe de placa y chips, esqueleto sobre el chasis común, compuertas G0 a G7 contra MAME y ESTADO.md). Úsalo cuando el usuario pida agregar, dar de alta o recompilar otro juego, saber qué haría falta para uno, o retomar uno que ya tiene carpeta en juegos/.
---

# Alta de un juego

Sigue `docs/ALTA-JUEGO.md` al pie de la letra. Ese documento manda; esta hoja solo dice cómo llevarlo a cabo.
Responde en español neutro de México, con tuteo.

La idea que lo ordena todo: **un juego se describe, no se programa desde cero**, como un driver de MAME. El cargador, el
planificador, el oráculo, el estado, el programa sin ventana, la ventana, el build y las pruebas de cada compuerta ya
existen. Si te ves escribiendo algo que otro juego ya tiene, para: va en `nucleos/` o en `placas/`.

## Si retomas un juego

Lee `juegos/<id>/ESTADO.md` y sigue desde la primera compuerta que no esté «hecha» o «acotada». No repitas las cerradas.
`python tools/alta/validar_juego.py juegos/<id>` dice qué `POR COMPLETAR (Gn)` quedan y dónde.

## Si es nuevo

1. Lee `docs/ALTA-JUEGO.md`, `docs/ESTANDAR.md` y `placas/comun/README.md`. Mira qué sistema es (Windows o macOS) y qué
   Python hay.
2. Pide al usuario solo lo que el flujo no puede averiguar: el set padre de MAME, los clones que quiere y dónde están las
   ROMs. Si ya lo dijo, o lo tienes en memoria, no lo pidas.
3. Corre el informe, que no escribe nada: `python tools/alta/nuevo_juego.py SET --informe` (con `--mame RUTA` si MAME no
   está en el PATH). Dice el camino, los chips que faltan y lo que no cabe.
4. **Cuéntale al usuario el camino en pocas líneas** y sigue, salvo que caiga en una de estas:
   - falta un núcleo y hay que descargarlo: pide permiso con nombre, origen, licencia y tamaño;
   - la placa está dentro de otro juego (camino C): primero se lleva a `placas/`, en su propio PR (`docs/MUDAR-JUEGO.md`);
   - la CPU principal no es un 68000 ni un Z80 (camino D), o hay algo que «no cabe todavía»: explica qué habría que agregar a lo común y
     acuerda con él cómo antes de escribirlo.
5. Crea la carpeta: `python tools/alta/nuevo_juego.py SET --clones todos`. No escribas a mano lo que la herramienta escribe.
6. Abre el modelo del camino y mantenlo a la vista: el juego que ya usa la placa, si existe (`juegos/ffight` en CPS1); si es propia,
   `juegos/snowbros` con un 68000 (`juegos/xmen` si trae chips de Konami), `juegos/pengo` con un Z80 y `juegos/ddragon` con un 6809 o
   con varias CPU que comparten memoria. Simpsons solo es modelo para una CPU Konami.
7. **Si la placa es nueva, mira quién más la lleva.** El informe lista los otros juegos del mismo driver de MAME: si alguno comparte la
   placa, escríbela en `placas/` desde el principio y díselo al usuario.

## Cada compuerta

- **Una a la vez, en orden** (G4 y G5 pueden ir en paralelo). Pasa su fila a `en curso`: eso activa sus pruebas.
- **Lee su parte de `docs/LECCIONES.md` antes de empezar.** Casi toda diferencia con MAME que parece del azar ya tiene ahí su
  causa. Vuelve a ella antes de acotar algo.
- **Rellena sus `POR COMPLETAR (Gn)` con datos medidos,** nunca inventados. Lo medido va a la ficha.
- **Compara todos los sets,** no solo el padre. `SOLO_PADRE=1` sirve para ir más rápido mientras escribes, pero no cierra la
  compuerta.
- **Las pruebas comunes no se copian ni se aflojan.** En `tests/test_<id>.py` van los números del juego y lo que solo tiene
  él. Si la común no sirve para el caso, cámbiala para todos.
- **Congruencia:** antes de inventar una opción, un nombre o una región, mira cómo se llama en el modelo.
- **Si el usuario pide las pruebas solo al final,** escribe G1 a G7 seguidas con la medida corta (el padre contra MAME) y corre todo una vez, con
  G7 escrita y antes de la primera fusión («Las pruebas, solo al final» en `docs/ALTA-JUEGO.md`). Si no lo pide, cada compuerta corre las suyas.
- **Solo se prueba lo que cambió.** `uv run python tools/pruebas.py` elige los juegos que cambiaste y, por lo que comparten varios, uno de cada
  placa («Qué se prueba» en `docs/ALTA-JUEGO.md`), y con eso se cierra la compuerta. La batería entera, `--todo`, tarda horas: córrela solo si el
  usuario la pide, igual que `--pendientes --minutos N`. Los `juegos/<id>/comparado.json` que escriba van en el commit de la compuerta.
- **G6 termina con la partida de 30 000 fotogramas** contra MAME en todos los sets (`CUADROS_PARTIDA=30000`).
- **Cierra con** las pruebas del juego, `validar_juego.py` sin errores y `uv run python tools/pruebas.py`, todo con las ROM y MAME.
  Guarda en la fila el comando exacto y su resultado.
- **Rama y PR pequeño.** Nunca directo en `main`. Cuando la compuerta pasa, haz commit, push y fusión sin preguntar y sigue
  con la siguiente; cuándo pasa y cuándo parar está en «De corrido» de `docs/ALTA-JUEGO.md`.
- **Si algo no se cumple,** no lo ocultes ni lo maquilles: di qué difiere, desde qué cuadro y la causa que mediste. Si cae en
  una parada de «De corrido», pregunta al usuario si lo da por «acotado»; si no, márcalo `acotada`, escribe «por aceptar» y
  sigue. No sigas con una divergencia sin explicar.
- **Lo que costó encontrar** se agrega a `docs/LECCIONES.md`, en su tema, en el mismo PR.

## Lo que no se hace

- Copiar código de MAME. Es referencia de datos y comportamiento; la procedencia y la licencia de cada componente van en la
  ficha.
- Descargar intérpretes, herramientas o pruebas sin permiso.
- Versionar ROMs, código generado o arte. Los archivos van en LF (CRLF solo en `.bat`, `.cmd` y `.ps1`) y se escriben con las
  herramientas de escritura, no con heredoc ni `echo`. Si un diff muestra cambios en todas las líneas, detente y avisa.

## Qué entregas al terminar cada compuerta

1. El código o los documentos de esa compuerta, en una rama nueva, con su PR fusionado si pasó.
2. Su fila en `juegos/<id>/ESTADO.md` con estado, evidencia, fecha y lo que quede pendiente o acotado.
3. Un resumen corto al usuario: qué quedó hecho, qué falló y qué no pudiste verificar.

## Si el flujo se queda corto

Si el juego trae algo que no cabe (otra protección, otro tipo de cuadro), no improvises en silencio: describe el hueco al
usuario y propón el cambio a lo común, y a `docs/ALTA-JUEGO.md`, en su propio PR.
