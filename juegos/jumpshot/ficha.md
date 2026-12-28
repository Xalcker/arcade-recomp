# Ficha: jumpshot

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

jumpshot

## Sets

Padre: jumpshot — Jump Shot (1985, Bally Midway).
Driver en MAME: `pacman/pacman.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| jumpshot | - | 1985 | Bally Midway | 2 | 1 | Jump Shot |
| jumpshotp | jumpshot | 1985 | Bally Midway | 2 | 1 | Jump Shot Engineering Sample |

### jumpshot (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 6e | 4096 | f00def9a | 465a7f368e61a1e6614d6eab0fa2c6319920eaa5 | maincpu | 0 | good | - |
| 6f | 4096 | f70deae2 | a8a8369e865b62cb9ed66d3de2396c6a5fced549 | maincpu | 1000 | good | - |
| 6h | 4096 | 894d6f68 | 8693ffc29587cdd1be0b42cede53f8f450a2c7fa | maincpu | 2000 | good | - |
| 6j | 4096 | f15a108a | db5c8394f688c6f889cadddeeae4fbca63c29a4c | maincpu | 3000 | good | - |
| 5e | 4096 | d9fa90f5 | 3c37fe077a77baa802230dddbc4bb2c05985d2bb | gfx1 | 0 | good | - |
| 5f | 4096 | 2ec711c1 | fcc3169f48eb7d4af533ad0169701e4230ff5a1f | gfx1 | 1000 | good | - |
| prom.7f | 32 | 872b42f3 | bbcd392ba3d2a5715e92fa0f7a7cf1e7e6e655a2 | proms | 0 | good | - |
| prom.4a | 256 | 0399f39f | e98f08da4666cab44e01acb760a1bd2fc858bc0d | proms | 20 | good | - |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | - |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

### jumpshotp (clon de jumpshot)

Jump Shot Engineering Sample

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| js6e.bin | 4096 | acc5e15e | c9516f2d0862b29a3efe19eb13ab68decd670ca8 | maincpu | 0 | good | - |
| js6f.bin | 4096 | 62b48ba4 | a17d8ca68de6116822cf4eff70eada04a3fbb4c3 | maincpu | 1000 | good | - |
| js6h.bin | 4096 | 7c9b5e30 | 44c7694b8bd774550ec865d133f5660b90350428 | maincpu | 2000 | good | - |
| js6j.bin | 4096 | 9f0c39f6 | 8714c9b0853206ec5d79155b4310195b46fafbf6 | maincpu | 3000 | good | - |
| 5e | 4096 | d9fa90f5 | 3c37fe077a77baa802230dddbc4bb2c05985d2bb | gfx1 | 0 | good | 5e |
| 5f | 4096 | 2ec711c1 | fcc3169f48eb7d4af533ad0169701e4230ff5a1f | gfx1 | 1000 | good | 5f |
| prom.7f | 32 | 872b42f3 | bbcd392ba3d2a5715e92fa0f7a7cf1e7e6e655a2 | proms | 0 | good | prom.7f |
| prom.4a | 256 | 0399f39f | e98f08da4666cab44e01acb760a1bd2fc858bc0d | proms | 20 | good | prom.4a |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | 82s126.1m |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | 82s126.3m |

## CPU principal

- Modelo según MAME: Zilog Z80 (`maincpu`).
- Reloj del dispositivo en MAME: 3072000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 3.072 MHz (el cristal de 18.432 MHz entre 6), sin esperas.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/namco-pacman`; medido en
  MAME en todos los sets. El espejo son los bits de la dirección que la placa no mira:

  | Direcciones | Espejo | Lectura | Escritura |
  |---|---|---|---|
  | 0x0000-0x3FFF | 0x8000 | ROM, 16 KB | nada |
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

  Los chips de todos los sets llevan líneas cruzadas: cuáles, en `src/jumpshot_juego.c`; las endereza el cargador.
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
- Interruptores de fábrica, como los lee el juego: `DSW1` y `DSW2`: 0xDD y 0x00.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `jumpshot`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Time | 02 2 Minutes; 03 3 Minutes; 01* 4 Minutes | - |
  | DSW1 | 04 | Player 1 Skin Tone | 04* Lighter; 00 Darker | - |
  | DSW1 | 08 | Player 2 Skin Tone | 08* Lighter; 00 Darker | - |
  | DSW1 | 10 | Free Play | 10* Off; 00 On | - |
  | DSW1 | 20 | 2 Players Game | 20 1 Credit; 00* 2 Credits | - |
  | DSW1 | 40 | Unknown | 40* Off; 00 On | - |
  | DSW1 | 80 | Unknown | 80* Off; 00 On | - |
  | IN0 | 10 | Unknown | 10* Off; 00 On | - |
  | IN1 | 10 | Service Mode | 10* Off; 00 On | - |
  | IN1 | 80 | Unknown | 80* Off; 00 On | - |

  `jumpshotp`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Time Limit | 02 Short; 03 Average; 01* Above Average | - |
  | DSW1 | 04 | Unknown | 04* Off; 00 On | - |
  | DSW1 | 08 | Players Skin Tone | 08* Lighter; 00 Darker | - |
  | DSW1 | 10 | Free Play | 10* Off; 00 On | - |
  | DSW1 | 20 | 2 Players Game | 20 1 Credit; 00* 2 Credits | - |
  | DSW1 | 40 | Unknown | 40* Off; 00 On | - |
  | DSW1 | 80 | Unknown | 80* Off; 00 On | - |
  | IN0 | 10 | Unknown | 10* Off; 00 On | - |
  | IN1 | 10 | Service Mode | 10* Off; 00 On | - |
  | IN1 | 80 | Unknown | 80* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 8 vías, 1 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): la misma en `mame/entrada.lua` y en `jumpshotrun`, por fotograma.
  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y los controles del jugador 1, uno distinto cada 40 fotogramas, los
  8 primeros: `((k / 40) * 7 + semilla) mod 5` (arriba, abajo, izquierda, derecha y el botón), con semilla 1. En el fotograma 0, nada.
- Puertos, medidos en todos los sets. `IN0` (0x5000): bits 0-3 la palanca 1 (arriba, izquierda, derecha y abajo), 5 la moneda 1, 6 la moneda
  2, 7 el crédito de servicio; `IN1` (0x5040): bits 0-3 la palanca 2 (arriba, izquierda, derecha y abajo), 4 el interruptor de prueba, 5 el
  botón del jugador 1, 6 el botón del jugador 2. Sin tocar nada se lee 0xFF y 0xFF.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la
  tiene cerrada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `jumpshotrun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 4000 400
- color main 4400 400
- ram main 4c00 400
- ram_sin_pila main 4c00 300

La pila anduvo entre 0x4FC6 y 0x4FF0 en 3000 fotogramas de partida (`jumpshotrun --pila`). `ram_sin_pila` deja fuera 0x4F00-0x4FFF, que son ella y los sprites. La posición de los
sprites y los registros del sonido solo se escriben: van como eventos.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) | MIT (retrorecomp, mismo titular) | la de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME | MIT (este repo) | MAME 0.289 como referencia |
| Chips de vídeo y de E/S | Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
