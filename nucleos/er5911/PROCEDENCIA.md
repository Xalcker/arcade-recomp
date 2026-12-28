# EEPROM ER5911 común: procedencia

La EEPROM serie ER5911 de 8 bits (128 celdas) de arcade-recomp, traída el 20 de diciembre de 2026. Es la que escribió Sunset Riders para su placa ([`Xalcker/sunsetriders-arcade-recomp`](https://github.com/Xalcker/sunsetriders-arcade-recomp), `src/machine/`), con el mismo titular y la misma licencia que este repo. La usan TMNT2 (`juegos/tmnt2/`) y, desde el 21 de diciembre de 2026, Sunset Riders (`juegos/ssriders/`).

## De dónde sale

| Archivo | Origen | Blob de git |
|---|---|---|
| `eeprom_er5911.c` | `sunsetriders-arcade-recomp`, `src/machine/eeprom_er5911.c`, más `er5911_escribiendo` y la 93C46 | `97c109bbcb438332dbfb3a43c99ad45b66b58082` |
| `eeprom_er5911.h` | `sunsetriders-arcade-recomp`, `src/machine/eeprom_er5911.h`, más `er5911_escribiendo` y la 93C46 | `fe01d1d0dcca9cd55bca1a802eb05165d3be2682` |

**Cambio del 28 de diciembre de 2026** (placas QSound de CPS1): se añadió la 93C46 de 8 bits (`er5911_init_93c46` y `er5911_do_93c46`), que es el mismo
autómata con otros comandos y con el tiempo de grabación. La ER5911 se comporta igual que antes, pero la estructura creció, así que los estados
guardados de los juegos que la llevan dejan de cargar. Los archivos anteriores eran `2020a55bc5c35caecac0d527d9bb35523ffca575` (`.c`) y
`c40e845abcba543f20cbd97dcfae22c69971abfd` (`.h`).

**Cambio del 23 de diciembre de 2026** (alta de X-Men): se añadió `er5911_escribiendo`, una consulta que no cambia el comportamiento
ni el tamaño de la estructura, para que la placa que mida la escritura interna sepa cuándo empieza. Los originales de Sunset eran
`b7c2d10f27e275eb7b1c099dc7b846f3772b60f0` (`.c`) y `2a87932dae817d650c4d3457bc1524ed1a961104` (`.h`).

- **Versión:** `main` de Sunset en `86f05bd1082aa87d767168cbbb7f5b0130e11c7d` (20 de diciembre de 2026). El último commit que tocó los dos archivos es `81216bbe980850e49a340df7ddd4e5992c7f8ce5` («F2: E/S, EEPROM ER5911, watchdog, IRQ 4 y protección», 12 de diciembre de 2026).
- **Cómo se trajo:** copia directa de los dos archivos; se comprobó que sus blobs eran los originales que se anotan abajo.
- **Comprobarlo:** `test_er5911.py` calcula los blobs sin git y, con `SUNSET_ROOT`, comprueba que la copia de Sunset sigue siendo la que se trajo. También: `git hash-object --no-filters eeprom_er5911.c eeprom_er5911.h`.
- **Cambios:** mientras Sunset vivía aparte, un cambio aquí había que copiarlo allá. Desde el 21 de diciembre de 2026 Sunset compila esta carpeta: si se cambia, se anota aquí (commit y blobs nuevos) y se corren las pruebas de los juegos que la usan. Los comentarios de los archivos dicen «Sunset Riders» porque nacieron en su repo; no se cambiaron para que los blobs sigan siendo los de arriba.

## Licencia

**MIT**, la de este repo y la de Sunset (`Copyright (c) 2026 Xalcker`). El código está **escrito de nuevo, no copiado** de MAME: sigue el comportamiento de `eeprom_serial_er5911_device` (`src/devices/machine/eepromser.cpp`, BSD-3-Clause), es decir, la máquina de estados, el bit ficticio 0 antes de los datos y los comandos según los dos bits altos de la dirección en la operación 00. Por eso no lleva aviso de terceros; la referencia a MAME en la cabecera es de comportamiento.

## Qué es y qué no es

- **Es:** el protocolo de las tres líneas que escribe el juego (CS, CLK y DI) y las dos que lee (DO y RDY): READ, WRITE, EWEN, EWDS y ERAL, con el bloqueo tras el reinicio. El estado inicial es la imagen de 128 bytes (el `.nv` de fábrica del set) o todo `0xFF`.
- **No modela:** el tiempo de la escritura interna (RDY vale siempre 1; X-Men y Simpsons la miden en su placa con `er5911_escribiendo`, 1750 µs como MAME; TMNT2 y Sunset Riders siguen con la EEPROM siempre lista) ni lo que no existe en el ER5911 (la variante 01 de los dos bits altos de la dirección en la operación 00, que se cuenta como no válida). Las direcciones de 128 o más se enmascaran (MAME avisa; aquí solo se cuentan).
- **También es la 93C46 de 8 bits,** como `eeprom_serial_93c46_8bit_device` de MAME: siete bits de dirección, ERASE de una celda, WRAL (graba todas sobre lo que hay) y lo que tarda cada cosa (1750 µs escribir, 1000 µs borrar una y 8000 µs todas). Mientras graba, DO vale 0 y no atiende. La de 16 bits no está.
- **El juego pone el cableado:** a qué puerto van las líneas (en TMNT2, DI, CS y CLK en el byte bajo de 0x1C0200 y DO y RDY en los bits 0 y 1 de 0x1C0102) y el ciclo en que cambia cada una (el bit de inicio tiene que llegar en un ciclo posterior al de la subida de CS).

## Quién lo usa

- **TMNT2** (`juegos/tmnt2/`, G2): desde el 20 de diciembre de 2026.
- **Sunset Riders** (`juegos/ssriders/`): desde el 21 de diciembre de 2026, cuando entró al repo; compila esta carpeta y su copia se borró.
- **X-Men** (`juegos/xmen/`) y, desde el 26 de diciembre de 2026, **Simpsons** (`juegos/simpsons/`), que hasta entonces usaba otra, la de su repo.
- **Las placas CPS1 con QSound** (`placas/cps1/`): la 93C46, desde el 28 de diciembre de 2026.

## Pruebas

```powershell
python -m unittest discover -s nucleos/er5911 -p "test_*.py"
```

- **`test_er5911.c`** (66 comprobaciones): READ de varias celdas, WRITE sin EWEN (no se graba) y con EWEN (se graba solo esa celda), EWDS, ERAL bloqueada y desbloqueada, el reinicio que bloquea de nuevo, el bit de inicio en el ciclo de la subida de CS, un CS que baja a mitad de comando y la imagen nula. En la 93C46, además, ERASE, WRAL, cuánto tarda cada operación y que mientras tanto no atiende. Compila sin avisos con `-std=c99 -Wall -Wextra`.
- **`test_er5911.py`:** los blobs de la tabla de arriba, los finales de línea LF, el commit y las licencias anotados y, con `SUNSET_ROOT`, que la copia de Sunset es idéntica.
