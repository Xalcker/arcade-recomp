# SHA-1 común: procedencia

SHA-1 (FIPS 180-1) de arcade-recomp, traído el 20 de diciembre de 2026. Es una **copia sin cambios**, byte a byte, de `shared/` de [`Xalcker/retrorecomp`](https://github.com/Xalcker/retrorecomp), la misma que ya lleva Sunset Riders en `src/common/`. Sirve para comprobar que cada ROM del usuario es la que MAME espera (junto con el CRC-32), en el cargador de sets de cada juego.

## De dónde sale

| Archivo | Origen | Blob de git |
|---|---|---|
| `sha1.c` | `retrorecomp`, `shared/sha1.c` | `db9e43026f4d5418cec9c31565f4028b8850ff47` |
| `sha1.h` | `retrorecomp`, `shared/sha1.h` | `720752e5f2313315c4d88f18a62c59f403f86673` |

- **Versión:** `origin/main` de retrorecomp en `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` (19 de octubre de 2026). El último commit que tocó los dos archivos es `181a6ac659f6482bdc1c028a681b646330459671` (13 de octubre de 2026).
- **Cómo se trajo:** con `git show origin/main:shared/<archivo>`, y se comprobó que los dos blobs son idénticos a los de `src/common/sha1.c` y `sha1.h` de Sunset.
- **Comprobarlo:** `test_sha1.py` calcula los blobs sin git (y, con `RETRORECOMP_ROOT`, comprueba que existen en el historial de retrorecomp). También: `git hash-object --no-filters sha1.c sha1.h`.
- **Un cambio local es un cambio de aquí a retrorecomp:** si hay que tocarlo, se toca en retrorecomp y se vuelve a copiar, anotando aquí el commit y los blobs nuevos.

## Licencia

**MIT**, la de retrorecomp (`Copyright (c) 2026 Xalcker`, el mismo titular y la misma licencia que arcade-recomp). Los archivos no llevan ningún aviso de terceros.

## Qué es

Una sola función, `sha1_hex(datos, largo, salida)`: el SHA-1 como 40 dígitos hexadecimales en minúsculas. No es criptografía para proteger nada: solo identifica archivos de ROM. Lo usa el cargador de sets (`juegos/tmnt2/src/tmnt2_load.c`) y lo usa Sunset (`ss_load.c`, con su propia copia).

## Pruebas

```powershell
python -m unittest discover -s nucleos/sha1 -p "test_*.py"
```

- **`test_sha1.c`:** los vectores del estándar (vacío, `abc`, los 448 bits y un millón de «a»). Compila sin avisos con `-std=c99 -Wall -Wextra`.
- **`test_sha1.py`:** el SHA-1 de 305 entradas deterministas (todos los largos de 0 a 300 bytes, que cruzan los límites de bloque de 56 y 64 bytes, y cuatro entradas grandes) contra `hashlib`; los blobs de la tabla de arriba, los finales de línea LF, el commit y la licencia anotados; y, con `RETRORECOMP_ROOT`, que el origen existe, y con `SUNSET_ROOT`, que la copia de Sunset es idéntica.
