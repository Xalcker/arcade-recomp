# Ficha: woodpeck

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

woodpeck

## Sets

Padre: woodpeck — Woodpecker (set 1) (1981, Amenip (Palcom Queen River)).
Driver en MAME: `pacman/pacman.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| woodpeck | - | 1981 | Amenip (Palcom Queen River) | 2 | 1 | Woodpecker (set 1) |
| woodpeca | woodpeck | 1981 | Amenip | 2 | 1 | Woodpecker (set 2) |

### woodpeck (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| f.bin | 4096 | 37ea66ca | 1779e2af8ffc72ec454a401cf6fa93e77e28576a | maincpu | 0 | good | - |
| i.bin | 4096 | cd115dba | 51dfa1966fa391654622cd4ffdd09007ec38ea02 | maincpu | 8000 | good | - |
| e.bin | 4096 | d40b2321 | 0418cb772e24b67fd1d04e06daed33e766c8bc3d | maincpu | 9000 | good | - |
| g.bin | 4096 | 024092f4 | 4b16a3ff101397af64fc89d9f93bbdb939c8e699 | maincpu | a000 | good | - |
| h.bin | 4096 | 18ef0fc8 | 4cf3854adbcdd4ca2d855c48acff39fce5be48f7 | maincpu | b000 | good | - |
| a.5e | 2048 | 15a87f62 | df6a6594ea8c6957e420b95e25ca33a9add13c09 | gfx1 | 0 | good | - |
| c.5h | 2048 | ab4abd88 | 04199a127556159878d719599d57a3548eb14a3c | gfx1 | 800 | good | - |
| b.5f | 2048 | 5b9ba95b | 6d963da936c26830a614b69c663fc1e20b70f9dc | gfx1 | 1000 | good | - |
| d.5j | 2048 | d7b80a45 | 8f4ef319b960ae0e2cb30910b7efe6c0691df2bb | gfx1 | 1800 | good | - |
| pr.8h | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | - |
| pr.4a | 256 | d8772167 | 782fa53f0de7262924a92d75f12a42bc4e44c812 | proms | 20 | good | - |
| pr.1k | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | - |
| pr.3k | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

### woodpeca (clon de woodpeck)

Woodpecker (set 2)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 0 | 4096 | b5ee8bca | b9a07dafa1b5ac26e28fd6520506c22b12881bc4 | maincpu | 0 | good | - |
| 1 | 4096 | c5ec2de6 | 4014c99761c184466f586848ed3685c0e4bc272c | maincpu | 8000 | good | - |
| 2 | 4096 | 07ea534e | d93a9c35be21558b553ae8234b7d7e6e7e7e07f0 | maincpu | 9000 | good | - |
| 3 | 4096 | a3a3253a | e623bf11063570b7a8617a4590a6050cb73f61a2 | maincpu | a000 | good | - |
| 4 | 4096 | 6c50546b | 1ca1c70a1722172036b30f99d7f6bf005dca9b79 | maincpu | b000 | good | - |
| 10.5f | 4096 | 0bf52102 | dfd8bb56e25b5599a7fdc9d7db8f9f5f2d7c4b03 | gfx1 | 0 | good | - |
| 11.5h | 4096 | 0ed8def8 | 542a6615b45776104f3731a34a899850bb40b5e0 | gfx1 | 1000 | good | - |
| pr.8h | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | pr.8h |
| pr.4a | 256 | d8772167 | 782fa53f0de7262924a92d75f12a42bc4e44c812 | proms | 20 | good | pr.4a |
| pr.1k | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | pr.1k |
| pr.3k | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | pr.3k |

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

  Los chips de todos los sets llevan líneas cruzadas: cuáles, en `src/woodpeck_juego.c`; las endereza el cargador.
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
- Interruptores de fábrica, como los lee el juego: `DSW1` y `DSW2`: 0xC9 y 0x00.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `woodpeck`, `woodpeca`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Coinage | 03 2 Coins/1 Credit; 01* 1 Coin/1 Credit; 02 1 Coin/2 Credits; 00 Free Play | - |
  | DSW1 | 0C | Lives | 00 1; 04 2; 08* 3; 0C 5 | - |
  | DSW1 | 30 | Bonus Life | 00* 5000; 10 10000; 20 15000; 30 None | - |
  | DSW1 | 40 | Cabinet | 40* Upright; 00 Cocktail | - |
  | DSW1 | 80 | Service Mode | 80* Off; 00 On | - |
  | IN0 | 10 | Rack Test (Cheat) | 10* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 4 vías, 1 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): la misma en `mame/entrada.lua` y en `woodpeckrun`, por fotograma.
  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y los controles del jugador 1, uno distinto cada 40 fotogramas, los
  8 primeros: `((k / 40) * 7 + semilla) mod 5` (arriba, abajo, izquierda, derecha y el botón), con semilla 1. En el fotograma 0, nada.
- Puertos, medidos en todos los sets. `IN0` (0x5000): bits 0-3 la palanca 1 (arriba, izquierda, derecha y abajo), 4 la prueba de tableros, 5
  la moneda 1, 6 la moneda 2, 7 el crédito de servicio; `IN1` (0x5040): bits 0-3 la palanca 2 (arriba, izquierda, derecha y abajo), 4 el
  botón del jugador 1, 5 Start 1, 6 Start 2, 7 el botón del jugador 2. Sin tocar nada se lee 0xFF y 0xFF.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la
  tiene cerrada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `woodpeckrun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 4000 400
- color main 4400 400
- ram main 4c00 400
- ram_sin_pila main 4c00 300

La pila anduvo entre 0x4FA2 y 0x4FC0 en 3000 fotogramas de partida (`woodpeckrun --pila`). `ram_sin_pila` deja fuera 0x4F00-0x4FFF, que son ella y los sprites. La posición de los
sprites y los registros del sonido solo se escriben: van como eventos.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) | MIT (retrorecomp, mismo titular) | la de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME | MIT (este repo) | MAME 0.289 como referencia |
| Chips de vídeo y de E/S | Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
