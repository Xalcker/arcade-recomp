# Ficha: mrtnt

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

mrtnt

## Sets

Padre: mrtnt — Mr. TNT (1983, Techstar (Telko license)).
Driver en MAME: `pacman/pacman.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| mrtnt | - | 1983 | Techstar (Telko license) | 2 | 1 | Mr. TNT |
| gorkans | mrtnt | 1983 | Techstar | 2 | 1 | Gorkans |

### mrtnt (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| tnt.1 | 4096 | 0e836586 | 5037b7c618f05bc3d6a33694729ae575b9aa7dbb | maincpu | 0 | good | - |
| tnt.2 | 4096 | 779c4c5b | 5ecac4f5b64b306c73d8f57d5260b586789b3055 | maincpu | 1000 | good | - |
| tnt.3 | 4096 | ad6fc688 | e5729e4e42a5b9b3a26de8a44b3a78b49c8b1d8e | maincpu | 2000 | good | - |
| tnt.4 | 4096 | d77557b3 | 689746653b1e19fbcddd0d71db2b86d1019235aa | maincpu | 3000 | good | - |
| tnt.5 | 4096 | 3038cc0e | f8f5927ea4cbfda8fa7546abd766ba2e8b020004 | gfx1 | 0 | good | - |
| tnt.6 | 4096 | 97634d8b | 4c0fa4bc44bbb4b4614b5cc05e811c469c0e78e8 | gfx1 | 1000 | good | - |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | - |
| 82s126.4a | 256 | 3eb3a8e4 | 19097b5f60d1030f8b82d9f1d3a241f93e5c75d6 | proms | 20 | good | - |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | - |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

### gorkans (clon de mrtnt)

Gorkans

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| gorkans8.rom | 2048 | 55100b18 | 8f657c1b2865987b60d95960c5297a82bb1cc6e0 | maincpu | 0 | good | - |
| gorkans4.rom | 2048 | b5c604bf | 0f3608d630fba9d4734a3ef30199a5d1a067cdff | maincpu | 800 | good | - |
| gorkans7.rom | 2048 | b8c6def4 | 58ac78fc5b3559ef771ca708a79089b7a00cf6b8 | maincpu | 1000 | good | - |
| gorkans3.rom | 2048 | 4602c840 | c77de0e991c44c2ee8a4537e264ac8fbb1b4b7db | maincpu | 1800 | good | - |
| gorkans6.rom | 2048 | 21412a62 | ece44c3204cf182db23b594ebdc051b51340ba2b | maincpu | 2000 | good | - |
| gorkans2.rom | 2048 | a013310b | 847ba7ca033eaf49245bef49d6513619edec3472 | maincpu | 2800 | good | - |
| gorkans5.rom | 2048 | 122969b2 | 0803e1ec5e5ed742ea83ff156ae75a2d48530f71 | maincpu | 3000 | good | - |
| gorkans1.rom | 2048 | f2524b11 | 1216b963e73c1de63cc323e361875f6810d83a05 | maincpu | 3800 | good | - |
| gorkgfx4.rom | 2048 | 39cd0dbc | 8d6882dad94b26da8f0737e7f7f99946fe273f1b | gfx1 | 0 | good | - |
| gorkgfx2.rom | 2048 | 33d52535 | e78ac5afa1ce996c41005c619ba2d2aa718497fc | gfx1 | 800 | good | - |
| gorkgfx3.rom | 2048 | 4b6b7970 | 1d8b65cad0b834fb920135fc907432042bc83db2 | gfx1 | 1000 | good | - |
| gorkgfx1.rom | 2048 | ed70bb3c | 7e51ddcf496f3b80fe186acc8bc6a0e574340346 | gfx1 | 1800 | good | - |
| gorkprom.4 | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | 82s123.7f |
| gorkprom.1 | 256 | 3eb3a8e4 | 19097b5f60d1030f8b82d9f1d3a241f93e5c75d6 | proms | 20 | good | 82s126.4a |
| gorkprom.3 | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | 82s126.1m |
| gorkprom.2 | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | 82s126.3m |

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

  Los chips de `mrtnt` llevan líneas cruzadas: cuáles, en `src/mrtnt_juego.c`; las endereza el cargador.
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

  `mrtnt`, `gorkans`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Coinage | 01 2 Coins/1 Credit; 03* 1 Coin/1 Credit; 02 1 Coin/2 Credits; 00 Free Play | - |
  | DSW1 | 0C | Lives | 0C 2; 08* 3; 04 4; 00 5 | - |
  | DSW1 | 30 | Bonus Life | 30* 75000; 20 100000; 10 125000; 00 150000 | - |
  | DSW1 | 40 | Cabinet | 40* Upright; 00 Cocktail | - |
  | DSW1 | 80 | Unknown | 80* Off; 00 On | - |
  | IN0 | 10 | Service Mode | 10* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 4 vías, 1 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): la misma en `mame/entrada.lua` y en `mrtntrun`, por fotograma.
  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y los controles del jugador 1, uno distinto cada 40 fotogramas, los
  8 primeros: `((k / 40) * 7 + semilla) mod 5` (arriba, abajo, izquierda, derecha y el botón), con semilla 1. En el fotograma 0, nada.
- Puertos, medidos en todos los sets. `IN0` (0x5000): bits 0-3 la palanca 1 (arriba, izquierda, derecha y abajo), 4 el interruptor de
  prueba, 5 la moneda 1, 7 la moneda 2; `IN1` (0x5040): bits 0-3 la palanca 2 (arriba, izquierda, derecha y abajo), 4 el botón del jugador
  1, 5 Start 1, 6 Start 2, 7 el botón del jugador 2. Sin tocar nada se lee 0xFF y 0xFF.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la
  tiene cerrada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `mrtntrun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 4000 400
- color main 4400 400
- ram main 4c00 400
- ram_sin_pila main 4c00 300

La pila anduvo entre 0x4FD9 y 0x4FF1 en 3000 fotogramas de partida (`mrtntrun --pila`). `ram_sin_pila` deja fuera 0x4F00-0x4FFF, que son ella y los sprites. La posición de los
sprites y los registros del sonido solo se escriben: van como eventos.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) | MIT (retrorecomp, mismo titular) | la de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME | MIT (este repo) | MAME 0.289 como referencia |
| Chips de vídeo y de E/S | Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
