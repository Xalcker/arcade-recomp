---
name: alta-juego
description: Agrega un arcade nuevo al monorepo arcade-recomp con el flujo estándar (ficha, compuertas G0 a G7, oráculo contra MAME y ESTADO.md). Úsalo cuando el usuario pida agregar, dar de alta o recompilar otro juego, o retomar uno que ya tiene carpeta en juegos/.
---

# Alta de un juego

Sigue `docs/ALTA-JUEGO.md` al pie de la letra. Ese documento manda; esta hoja solo dice cómo llevarlo a cabo.
Responde en español neutro de México, con tuteo.

## Antes de empezar

1. Lee `docs/ALTA-JUEGO.md`, `docs/ORACULO.md` y `docs/PLAN.md`. Si existe `juegos/<id>/ESTADO.md`, léelo: retomas desde la
   primera compuerta que no esté «hecha» o «acotada». No repitas las que ya están cerradas.
2. Pide al usuario solo lo que el flujo no puede averiguar: el set padre de MAME, los clones que quiere y dónde están las
   ROMs. Todo lo demás sale de `mame -listxml` y del código de los juegos que ya existen.
   Si el juego es nuevo, la ficha y `ESTADO.md` se crean con
   `python tools/alta/ficha_desde_mame.py SET --clones todos --carpeta juegos` (con `--mame RUTA` si MAME no está en el
   PATH). No rellenes a mano lo que la herramienta ya sabe y no pises una ficha existente.
3. Comprueba el sistema (Windows o macOS) y qué Python hay instalado antes de ejecutar nada. No descargues intérpretes,
   herramientas ni pruebas: pide permiso con nombre, origen y tamaño.

## Cómo se trabaja

- **Una compuerta a la vez, en orden** (G4 y G5 pueden ir en paralelo). No empieces la siguiente sin la evidencia de la
  anterior escrita en `ESTADO.md`.
- **Cada compuerta, una rama y un PR pequeño.** Nunca directo en `main`. Cuando la compuerta pasa, haz commit, push y
  fusión sin preguntar y sigue con la siguiente; cuándo pasa y cuándo parar está en «De corrido» de `docs/ALTA-JUEGO.md`.
- **Evidencia, no opinión:** guarda el comando exacto y su resultado. Un volcado se valida con `oraculo.py validar` y se
  compara con `oraculo.py comparar`.
- **Antes de cerrar una compuerta** corre `python tools/alta/validar_juego.py juegos/<id>` (con `--roms`, `--mame` y
  `--volcado` cuando apliquen). Si da errores, la compuerta no se marca `hecha` ni `acotada`. Los `POR COMPLETAR` de la
  ficha se rellenan con datos medidos, nunca inventados.
- **Si algo no se cumple,** no lo ocultes ni lo maquilles: describe qué difiere, desde qué cuadro y la causa que mediste.
  Si cae en una parada de «De corrido», pregunta al usuario si lo da por «acotado»; si no, márcalo `acotada`, escribe «por
  aceptar» y sigue. No sigas con una divergencia sin explicar.
- **Congruencia con los demás juegos:** antes de inventar una opción, un nombre o una región, mira cómo lo hacen
  `simpsons` y `ssriders`. Usa los mismos nombres de opciones de línea de comandos y el mismo formato de oráculo.
- **MAME** es referencia de datos y comportamiento. No copies su código. Anota la procedencia y la licencia de cada
  componente en la ficha.
- **Archivos:** LF (CRLF solo en `.bat`, `.cmd` y `.ps1`); nada de ROMs, código generado ni arte en el repo; escribe
  archivos con las herramientas de escritura, no con heredoc ni `echo`. Si un diff muestra cambios en todas las líneas,
  detente y avisa.

## Qué entregas al terminar cada compuerta

1. El código o los documentos de esa compuerta, en una rama nueva, con su PR fusionado si pasó.
2. La fila de la compuerta en `juegos/<id>/ESTADO.md` con estado, evidencia, fecha y lo que quede pendiente o acotado.
3. Un resumen corto al usuario: qué quedó hecho, qué falló y qué no pudiste verificar.

## Si el flujo se queda corto

El flujo es v0. Si el juego trae algo que no cabe (otra CPU, otra protección, otro tipo de cuadro), no improvises en
silencio: describe el hueco al usuario y propón el cambio a `docs/ALTA-JUEGO.md` en su propio PR.
