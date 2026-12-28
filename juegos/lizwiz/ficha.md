# Ficha: lizwiz

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

lizwiz

## Sets

Padre: lizwiz — Lizard Wizard (1985, Techstar (Sunn license)).
Driver en MAME: `pacman/pacman.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| lizwiz | - | 1985 | Techstar (Sunn license) | 2 | 1 | Lizard Wizard |

### lizwiz (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 6e.cpu | 4096 | 32bc1990 | 467c9d70e07f403b6b9118aebe4e6d0abb40a5c1 | maincpu | 0 | good | - |
| 6f.cpu | 4096 | ef24b414 | 12fce48008c4f9387df0c84f3b0d7c5a1b35d898 | maincpu | 1000 | good | - |
| 6h.cpu | 4096 | 30bed83d | 8c2458f98320c6887580c71632b544da0a582ba2 | maincpu | 2000 | good | - |
| 6j.cpu | 4096 | dd09baeb | f91447ec1f06bf95106e6872d80dcb82e1d42ffb | maincpu | 3000 | good | - |
| wiza | 4096 | f6dea3a6 | ec0b123fd2e6de6681ca14f35fda249b2c2ec44f | maincpu | 8000 | good | - |
| wizb | 4096 | f27fb5a8 | 3ea384a1064302709d97fc16b347d3c012e90ac7 | maincpu | 9000 | good | - |
| 5e.cpu | 4096 | 45059e73 | c960cd5720bfa21db73e1000fe8be7d5baf2a3a1 | gfx1 | 0 | good | - |
| 5f.cpu | 4096 | d2469717 | 194c8f816e5ff7614b3db4f355223667105738fa | gfx1 | 1000 | good | - |
| 7f.cpu | 32 | 7549a947 | 4f2c3e7d6c38f0b9a90317f91feb3f86c9a0d0a5 | proms | 0 | good | - |
| 4a.cpu | 256 | 5fdca536 | 3a09b29374031aaa3722932aff974a467b3bb201 | proms | 20 | good | - |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | - |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

## CPU principal

- Modelo según MAME: Zilog Z80 (`maincpu`).
- Reloj del dispositivo en MAME: 3072000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 3.072 MHz (el cristal de 18.432 MHz entre 6), sin esperas.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/namco-pacman`; medido en
  MAME en todos los sets. El espejo son los bits de la dirección que la placa no mira:

  | Direcciones | Espejo | Lectura | Escritura |
  |---|---|---|---|
  | 0x0000-0x3FFF | — | ROM, 16 KB | nada |
  | 0x8000-0xBFFF | — | otros 16 KB de ROM | nada |
  | 0x4000-0x43FF | 0xA000 | RAM de vídeo: la loseta | la misma |
  | 0x4400-0x47FF | 0xA000 | RAM de color: la paleta de la loseta | la misma |
  | 0x4800-0x4BFF | 0xA000 | 0xBF: no hay ningún chip habilitado | nada |
  | 0x4C00-0x4FEF | 0xA000 | RAM de trabajo | la misma |
  | 0x4FF0-0x4FFF | 0xA000 | RAM de los 8 sprites (forma y paleta) | la misma |
  | 0x5000-0x5007 | 0xAF38 | `IN0` | latch LS259, un bit por dirección: 0 IRQ, 1 sonido, 3 volteo, 4 y 5 luces de Start, 6 monedero, 7 contador de monedas |
  | 0x5040 | 0xAF3F | `IN1` | los registros del sonido y de los sprites, en su fila |
  | 0x5080 | 0xAF3F | `DSW1` | lo mismo |
  | 0x5040-0x505F | 0xAF00 | la de arriba que toque | registros del WSG (4 bits), uno por dirección |
  | 0x5060-0x506F | 0xAF00 | la de arriba que toque | posición X e Y de los 8 sprites |
  | 0x50C0 | 0xAF3F | `DSW2` | perro guardián |
  | Puerto 0x00 | — | nada | el byte del vector de la interrupción |

  Ningún chip lleva las líneas cruzadas.
- Vector y nivel de la IRQ de vídeo: la única línea INT del Z80. IM 1, con la rutina en 0x0038.

## CPU de sonido y chips

- Namco WSG (`namco`, audio): 96000 Hz.
- Dispositivos según MAME: `z80`, `ls259`, `namco_wsg`.
- Mapa de memoria de la CPU de sonido y de los chips: no hay CPU de sonido. Los registros del WSG están en 0x5040-0x505F del Z80 y el bit
  1 del latch enciende el sonido. Lo que hace cada registro está en [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md).

## Vídeo

- Pantalla `screen`: raster, 288x224 visibles, rotación 90, 60.606061 Hz.
- Reloj de píxel 6144000 Hz; total 384x264; horizontal visible 0 a 288, vertical visible 0 a 224.
- Línea en la que se pide la IRQ de vídeo: la 224, al empezar el vblank, si el bit 0 del latch está en 1. Sigue pedida hasta que el
  juego lo pone en 0. Lo que se midió de la placa está en la ficha de [`puckman`](../puckman/ficha.md).
- IRQ de nivel 1 en la línea 224, hasta que el juego la reconoce.
- Perro guardián de 16 cuadros.

## Almacenamiento

- Sin EEPROM ni NVRAM según MAME.
- Imagen de fábrica: ninguna. El récord se pierde al apagar la máquina.
- Interruptores de fábrica, como los lee el juego: `DSW1` y `DSW2`: 0xFB y 0x00.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `lizwiz`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Coinage | 01 2 Coins/1 Credit; 03* 1 Coin/1 Credit; 02 1 Coin/2 Credits; 00 Free Play | - |
  | DSW1 | 0C | Lives | 0C 2; 08* 3; 04 4; 00 5 | - |
  | DSW1 | 30 | Bonus Life | 30* 75000; 20 100000; 10 125000; 00 150000 | - |
  | DSW1 | 40 | Difficulty | 40* Normal; 00 Hard | - |
  | DSW1 | 80 | Unknown | 80* Off; 00 On | - |
  | IN0 | 10 | Service Mode | 10* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 8 vías, 1 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): la misma en `mame/entrada.lua` y en `lizwizrun`, por fotograma.
  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y los controles del jugador 1, uno distinto cada 40 fotogramas, los
  8 primeros: `((k / 40) * 7 + semilla) mod 5` (arriba, abajo, izquierda, derecha y el botón), con semilla 1. En el fotograma 0, nada.
- Puertos, medidos en todos los sets. `IN0` (0x5000): bits 0-3 la palanca 1 (arriba, izquierda, derecha y abajo), 4 el interruptor de
  prueba, 5 la moneda 1, 7 la moneda 2; `IN1` (0x5040): bits 0-3 la palanca 2 (arriba, izquierda, derecha y abajo), 4 el botón del jugador
  1, 5 Start 1, 6 Start 2, 7 el botón del jugador 2. Sin tocar nada se lee 0xFF y 0xFF.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la
  tiene cerrada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `lizwizrun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 4000 400
- color main 4400 400
- ram main 4c00 400
- ram_sin_pila main 4c00 300

La pila anduvo entre 0x4FCF y 0x4FF1 en 3000 fotogramas de partida (`lizwizrun --pila`). `ram_sin_pila` deja fuera 0x4F00-0x4FFF, que son ella y los sprites. La posición de los
sprites y los registros del sonido solo se escriben: van como eventos.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) | MIT (retrorecomp, mismo titular) | la de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME | MIT (este repo) | MAME 0.289 como referencia |
| Chips de vídeo y de E/S | Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
