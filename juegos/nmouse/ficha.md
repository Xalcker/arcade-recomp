# Ficha: nmouse

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

nmouse

## Sets

Padre: nmouse — Naughty Mouse (set 1) (1981, Amenip (Palcom Queen River)).
Driver en MAME: `pacman/pacman.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| nmouse | - | 1981 | Amenip (Palcom Queen River) | 2 | 0 | Naughty Mouse (set 1) |
| nmouseb | nmouse | 1981 | Amenip Nova Games Ltd. | 2 | 0 | Naughty Mouse (set 2) |

### nmouse (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| naumouse.d7 | 2048 | e447ecfa | 45bce93f4a4e1c9994fb6b0c81691a14cae43ae5 | maincpu | 0 | good | - |
| naumouse.d6 | 2048 | 2e6f13d9 | 1278bd1ddd84ac5b956cb4d25c151871fab2b1d9 | maincpu | 800 | good | - |
| naumouse.e7 | 2048 | 44a80f97 | d06ffd96c72c3c8a3c71df564e8f5f9fb289b398 | maincpu | 1000 | good | - |
| naumouse.e6 | 2048 | 9c7a46bd | 04771a99295fc6d3c41807e2c4437ff4e7e4ba4a | maincpu | 1800 | good | - |
| naumouse.h7 | 2048 | 5bc94c5d | 9238add33bbde151532b7ce3917566d9b4f67c62 | maincpu | 2000 | good | - |
| naumouse.h6 | 2048 | 1af29e22 | 628291aa97f5f88793f624af66a0c2b021328ef9 | maincpu | 2800 | good | - |
| naumouse.j7 | 2048 | cc3be185 | 92fdc87256d16c4e400da83e3ca2786012766767 | maincpu | 3000 | good | - |
| naumouse.j6 | 2048 | 66b3e5dc | 0ca7e67ef0ff908bb9953399f024e8b1aaf74e55 | maincpu | 3800 | good | - |
| naumouse.d5 | 2048 | 2ea7cc3f | ffeca1c382a7ae0cd898eab2905a0e8e96b95bee | gfx1 | 0 | good | - |
| naumouse.h5 | 2048 | 0511fcea | 52a498ca024b5c758ad0c978d3f67cdbbf2c56d3 | gfx1 | 800 | good | - |
| naumouse.e5 | 2048 | f5a627cd | 2b8bc6d29e2aead924423a232c130151c8a8ebe5 | gfx1 | 1000 | good | - |
| naumouse.j5 | 2048 | 65f2580e | 769905837b98736ef2bfcaafa7820083dad80c57 | gfx1 | 1800 | good | - |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | - |
| naumouse.a4 | 256 | d8772167 | 782fa53f0de7262924a92d75f12a42bc4e44c812 | proms | 20 | good | - |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | - |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

### nmouseb (clon de nmouse)

Naughty Mouse (set 2)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| naumouse.d7 | 2048 | e447ecfa | 45bce93f4a4e1c9994fb6b0c81691a14cae43ae5 | maincpu | 0 | good | naumouse.d7 |
| naumouse.d6 | 2048 | 2e6f13d9 | 1278bd1ddd84ac5b956cb4d25c151871fab2b1d9 | maincpu | 800 | good | naumouse.d6 |
| naumouse.e7 | 2048 | 44a80f97 | d06ffd96c72c3c8a3c71df564e8f5f9fb289b398 | maincpu | 1000 | good | naumouse.e7 |
| naumouse.e6 | 2048 | 9c7a46bd | 04771a99295fc6d3c41807e2c4437ff4e7e4ba4a | maincpu | 1800 | good | naumouse.e6 |
| snatch2.bin | 2048 | 405aa389 | 687c82d94309c4ed83b72d656dbe7068b1de1b44 | maincpu | 2000 | good | - |
| snatch6.bin | 2048 | f58e7df4 | a0853374a2a8c3ab572154d12e2e6297c97bd8b9 | maincpu | 2800 | good | - |
| snatch3.bin | 2048 | 06fb18ec | ad57ffdb0fc5acdddeb85c4ce3ad618124fd7a6d | maincpu | 3000 | good | - |
| snatch7.bin | 2048 | d187b82b | db739d5894a7fbfbc2e384ee1bdfe170935b2df7 | maincpu | 3800 | good | - |
| naumouse.d5 | 2048 | 2ea7cc3f | ffeca1c382a7ae0cd898eab2905a0e8e96b95bee | gfx1 | 0 | good | naumouse.d5 |
| naumouse.h5 | 2048 | 0511fcea | 52a498ca024b5c758ad0c978d3f67cdbbf2c56d3 | gfx1 | 800 | good | naumouse.h5 |
| naumouse.e5 | 2048 | f5a627cd | 2b8bc6d29e2aead924423a232c130151c8a8ebe5 | gfx1 | 1000 | good | naumouse.e5 |
| snatch11.bin | 2048 | 330230a5 | 3de4e454dd51b2ef05b5e1c74c8d12f8cb3f42ef | gfx1 | 1800 | good | - |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | 82s123.7f |
| naumouse.a4 | 256 | d8772167 | 782fa53f0de7262924a92d75f12a42bc4e44c812 | proms | 20 | good | naumouse.a4 |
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

  Los chips de todos los sets llevan líneas cruzadas: cuáles, en `src/nmouse_juego.c`; las endereza el cargador.
- Vector y nivel de la IRQ de vídeo: la única línea INT del Z80. IM 2, con la entrada de la tabla en 0x0040. La placa cambia el byte que escribe el juego: 0xBF por 0x3C y 0xC6 por 0x40.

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

  `nmouse`, `nmouseb`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Coinage | 03 2 Coins/1 Credit; 01* 1 Coin/1 Credit; 02 1 Coin/2 Credits; 00 Free Play | - |
  | DSW1 | 0C | Lives | 00 1; 04 2; 08* 3; 0C 5 | - |
  | DSW1 | 30 | Bonus Life | 00* 5000; 10 10000; 20 15000; 30 None | - |
  | DSW1 | 40 | Difficulty | 40* Normal; 00 Hard | - |
  | DSW1 | 80 | Unknown | 80* Off; 00 On | - |
  | IN0 | 10 | Rack Test (Cheat) | 10* Off; 00 On | - |
  | IN1 | 10 | Service Mode | 10* Off; 00 On | - |
  | IN1 | 80 | Cabinet | 80* Upright; 00 Cocktail | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 4 vías: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): la misma en `mame/entrada.lua` y en `nmouserun`, por fotograma.
  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y los controles del jugador 1, uno distinto cada 40 fotogramas, los
  8 primeros: `((k / 40) * 7 + semilla) mod 4` (arriba, abajo, izquierda, derecha), con semilla 1. En el fotograma 0, nada.
- Puertos, medidos en todos los sets. `IN0` (0x5000): bits 0-3 la palanca 1 (arriba, izquierda, derecha y abajo), 4 la prueba de tableros, 5
  la moneda 1, 6 la moneda 2, 7 el crédito de servicio; `IN1` (0x5040): bits 0-3 la palanca 2 (arriba, izquierda, derecha y abajo), 4 el
  interruptor de prueba, 5 Start 1, 6 Start 2, 7 el tipo de mueble. Sin tocar nada se lee 0xFF y 0xFF.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la
  tiene cerrada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `nmouserun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 4000 400
- color main 4400 400
- ram main 4c00 400
- ram_sin_pila main 4c00 300

La pila anduvo entre 0x4FA2 y 0x4FC0 en 3000 fotogramas de partida (`nmouserun --pila`). `ram_sin_pila` deja fuera 0x4F00-0x4FFF, que son ella y los sprites. La posición de los
sprites y los registros del sonido solo se escriben: van como eventos.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) | MIT (retrorecomp, mismo titular) | la de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME | MIT (este repo) | MAME 0.289 como referencia |
| Chips de vídeo y de E/S | Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
