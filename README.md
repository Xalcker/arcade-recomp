# arcade-recomp

Recompilaciones estáticas de arcades a partir de sets de MAME, con núcleos de CPU y chips compartidos y un solo launcher al que se agregan o quitan juegos.

**Estado:** fase 0 hecha (13 de diciembre de 2026). Todavía no hay código; el plan y sus fases están en [`docs/PLAN.md`](docs/PLAN.md).

## Decisiones

- **Un monorepo privado:** núcleos, launcher y juegos son carpetas del mismo repo. Simpsons y Sunset Riders siguen en sus repos (`simpsons-arcade-recomp` y `sunsetriders-arcade-recomp`) hasta que adopten el núcleo compartido (fase 3).
- **Licencia MIT.** El código de terceros conserva su aviso: ymfm (BSD-3-Clause) y Musashi (MIT).
- **MAME 0.289 es dependencia de desarrollo.** Vive fuera del repo y solo sirve como referencia de datos y comportamiento; no se copia su código.
- **K053260:** versión sin decidir. Primero hay que compararla con MAME.

## Reglas

- Nunca se versionan archivos de los juegos, código generado a partir de ellos ni su arte (`.gitignore` los excluye).
- Finales de línea LF, salvo `.bat`, `.cmd` y `.ps1` (CRLF).
- Los commits usan el email noreply de la cuenta de GitHub.
