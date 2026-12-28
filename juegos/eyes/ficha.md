# Ficha: eyes

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

eyes

## Sets

Padre: eyes — Eyes (US, set 1) (1982, Techstar (Rock-Ola license)).
Driver en MAME: `pacman/pacman.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| eyes | - | 1982 | Techstar (Rock-Ola license) | 2 | 1 | Eyes (US, set 1) |
| eyes2 | eyes | 1982 | Techstar (Rock-Ola license) | 2 | 1 | Eyes (US, set 2) |
| eyesb | eyes | 1982 | bootleg | 2 | 1 | Eyes (bootleg, set 1) |
| eyeszac | eyes | 1982 | Techstar (Zaccaria license) | 2 | 1 | Eyes (Italy) |
| eyeszacb | eyes | 1982 | bootleg | 2 | 1 | Eyes (bootleg, set 2, decrypted) |

### eyes (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| d7 | 4096 | 3b09ac89 | a8f1c918da74495bb73172f39364dada38ae4713 | maincpu | 0 | good | - |
| e7 | 4096 | 97096855 | 10d3b164bbbe5eee86e881a1434f0c114ee8adff | maincpu | 1000 | good | - |
| f7 | 4096 | 731e294e | 96c0308c146dbd85e244c4530af9ae8df78c86de | maincpu | 2000 | good | - |
| h7 | 4096 | 22f7a719 | eb000b606ecedd52bebbb232e661fb1ef205f8b0 | maincpu | 3000 | good | - |
| d5 | 4096 | d6af0030 | 652b779533e3f00e81cc102b78d367d503b06f33 | gfx1 | 0 | good | - |
| e5 | 4096 | a42b5201 | 2e5cede3b6039c7bd5230de27d02aaa3f35a7b64 | gfx1 | 1000 | good | - |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | - |
| 82s129.4a | 256 | d8d78829 | 19820d1651423210083a087fb70ebea73ad34951 | proms | 20 | good | - |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | - |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

### eyes2 (clon de eyes)

Eyes (US, set 2)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| g38201.7d | 4096 | 2cda7185 | 7ec3ee9bb90e6a1d83ad3aa12fd62184e07b1399 | maincpu | 0 | good | - |
| g38202.7e | 4096 | b9fe4f59 | 2d97dc1a0458b406ca0c50d6b8bd0dbe58d21464 | maincpu | 1000 | good | - |
| g38203.7f | 4096 | d618ba66 | 76d93d8bc09bafac464ebfd002869e21535a365b | maincpu | 2000 | good | - |
| g38204.7h | 4096 | cf038276 | bcf4e129a151e2245e630cf865ce6cb009b405a5 | maincpu | 3000 | good | - |
| g38205.5d | 4096 | 03b1b4c7 | a90b2fbaee2888ee4f0bcdf80a069c8594ef5ea1 | gfx1 | 0 | good | - |
| g38206.5e | 4096 | a42b5201 | 2e5cede3b6039c7bd5230de27d02aaa3f35a7b64 | gfx1 | 1000 | good | e5 |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | 82s123.7f |
| 82s129.4a | 256 | d8d78829 | 19820d1651423210083a087fb70ebea73ad34951 | proms | 20 | good | 82s129.4a |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | 82s126.1m |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | 82s126.3m |

### eyesb (clon de eyes)

Eyes (bootleg, set 1)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 1.bin | 2048 | 339d279a | bc2a7801b9f94782f260346255f84a0e84729f01 | maincpu | 0 | good | - |
| 5.bin | 2048 | 1b68a61d | 348ef7b19934b000b03c74bec4796f1089dfc5eb | maincpu | 800 | good | - |
| 2.bin | 2048 | d4f9aaf8 | 1e450a7ecf42f9bc2d58823907930dd7aa454215 | maincpu | 1000 | good | - |
| 6.bin | 2048 | 6b41bb80 | aa3555833a2e8e596e126a749fe12853e4aa05b1 | maincpu | 1800 | good | - |
| 3.bin | 2048 | 748e0e48 | 857de6f7fe79a2613a93fb3efd981edb64c0190e | maincpu | 2000 | good | - |
| 7.bin | 2048 | 7b7f4a74 | 373229de4ed25d577fe15deb3b6bc36786988284 | maincpu | 2800 | good | - |
| 4.bin | 2048 | 367a3884 | d55d7eca56412661adac1849a398298670e86d15 | maincpu | 3000 | good | - |
| 8.bin | 2048 | 2baaadae | 7b20ed5935e9a4f793f690bab2a6bc0db44d12af | maincpu | 3800 | good | - |
| 9.bin | 2048 | 342c0653 | d07e3d4528b72e54a1b5dbed009cce765a5a086f | gfx1 | 0 | good | - |
| 12.bin | 2048 | 99af4b30 | 6a0939ff2fa7ae39a960dd4d9f9b7c01f57647c5 | gfx1 | 800 | good | - |
| 10.bin | 2048 | b247b82c | 8c10a8ef5e79b0b5fefad6eb77bfa68a0ca18035 | gfx1 | 1000 | good | - |
| 11.bin | 2048 | aaa7a537 | 571d981ed2aad62d7c7f2798e9084228d45523d4 | gfx1 | 1800 | good | - |
| 7051.bin | 32 | 2c3cc909 | 32d68d4cfdf9f3e7351353428d268c763e809c63 | proms | 0 | good | - |
| 7051-3.bin | 256 | d8d78829 | 19820d1651423210083a087fb70ebea73ad34951 | proms | 20 | good | 82s129.4a |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | 82s126.1m |
| 7051-2.bin | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | 82s126.3m |

### eyeszac (clon de eyes)

Eyes (Italy)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 1.7e | 4096 | e555b265 | ef3138d3d52b678bf26e8c2299719cca08eef4bf | maincpu | 0 | good | - |
| 2.7f | 4096 | d6d73eb5 | b0c51afc09dd62bdda70710d57ae5b90a5e981ac | maincpu | 1000 | good | - |
| 3.7h | 4096 | 604c940c | a611c30e42492fc35d2a215dfc8c3ebda82909f7 | maincpu | 2000 | good | - |
| 4.7i | 4096 | acc9cd8b | d7fcf1b4b3466ee2187f82080634346a5427385e | maincpu | 3000 | good | - |
| 5.5d | 4096 | d6af0030 | 652b779533e3f00e81cc102b78d367d503b06f33 | gfx1 | 0 | good | d5 |
| 6.5f | 4096 | a42b5201 | 2e5cede3b6039c7bd5230de27d02aaa3f35a7b64 | gfx1 | 1000 | good | e5 |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | 82s123.7f |
| 82s129.4a | 256 | d8d78829 | 19820d1651423210083a087fb70ebea73ad34951 | proms | 20 | good | 82s129.4a |
| 82s126.1m | 256 | a9cc86bf | bbcec0570aeceb582ff8238a4bc8546a23430081 | namco | 0 | good | 82s126.1m |
| 82s126.3m | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | 82s126.3m |

### eyeszacb (clon de eyes)

Eyes (bootleg, set 2, decrypted)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| zacb_11.bin | 2048 | 69c1602a | 47b0935406b7ee2f414de58da1d4e81c6277a0c2 | maincpu | 0 | good | - |
| zacb_1.bin | 2048 | a4a9d7a0 | f0b807d2fa347e50df52971aa7539a88f342bad6 | maincpu | 0 | good | - |
| zacb_5.bin | 2048 | c32b3f73 | 80d2e987f0318b984e5c7c4d0b5faa262eebeca4 | maincpu | 800 | good | - |
| zacb_2.bin | 2048 | 195b9473 | 62eb16af38cc9004787dc55433ed3db11af44a4b | maincpu | 1000 | good | - |
| zacb_6.bin | 2048 | 292886cb | e77c3724c7cd8cd95014194ba4bb2f7e04afb0dd | maincpu | 1800 | good | - |
| zacb_3.bin | 2048 | ff94b015 | 6d8f43db3c98cadb35f70e3bff788e653dc132cd | maincpu | 2000 | good | - |
| zacb_7.bin | 2048 | 9271c58c | e6b8f1807c5852ae4e822d80719a4e8f8b036c31 | maincpu | 2800 | good | - |
| zacb_4.bin | 2048 | 965cf32b | 68cc573a24c74f2ab417d0330fc9523e77fda961 | maincpu | 3000 | good | - |
| zacb_8.bin | 2048 | c254e92e | 023b45403ebc69c29516d77950dc69f05a1a130c | maincpu | 3800 | good | - |
| x.bin | 2048 | 59dce22e | 81eaef3e4d8299b5133b62d04460abfa519696f5 | gfx1 | 0 | good | - |
| c.bin | 2048 | aaa7a537 | 571d981ed2aad62d7c7f2798e9084228d45523d4 | gfx1 | 800 | good | - |
| b.bin | 2048 | 1969792b | 7c3e2ace75402ad227e6437785b7cfec4db88db8 | gfx1 | 1000 | good | - |
| p.bin | 2048 | 99af4b30 | 6a0939ff2fa7ae39a960dd4d9f9b7c01f57647c5 | gfx1 | 1800 | good | - |
| 82s123.7f | 32 | 2fc650bd | 8d0268dee78e47c712202b0ec4f1f51109b1f2a5 | proms | 0 | good | 82s123.7f |
| 82s129.4a | 256 | d8d78829 | 19820d1651423210083a087fb70ebea73ad34951 | proms | 20 | good | 82s129.4a |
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

  Los chips de `eyes`, `eyes2`, `eyesb`, `eyeszac` llevan líneas cruzadas: cuáles, en `src/eyes_juego.c`; las endereza el cargador.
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

  `eyes`, `eyes2`, `eyesb`, `eyeszac`, `eyeszacb`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 03 | Coinage | 01 2 Coins/1 Credit; 03* 1 Coin/1 Credit; 02 1 Coin/2 Credits; 00 Free Play | - |
  | DSW1 | 0C | Lives | 0C 2; 08* 3; 04 4; 00 5 | - |
  | DSW1 | 30 | Bonus Life | 30* 50000; 20 75000; 10 100000; 00 125000 | - |
  | DSW1 | 40 | Cabinet | 40* Upright; 00 Cocktail | - |
  | DSW1 | 80 | Unknown | 80* Off; 00 On | - |
  | IN0 | 10 | Service Mode | 10* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 4 vías, 1 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): la misma en `mame/entrada.lua` y en `eyesrun`, por fotograma.
  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y los controles del jugador 1, uno distinto cada 40 fotogramas, los
  8 primeros: `((k / 40) * 7 + semilla) mod 5` (arriba, abajo, izquierda, derecha y el botón), con semilla 1. En el fotograma 0, nada.
- Puertos, medidos en todos los sets. `IN0` (0x5000): bits 0-3 la palanca 1 (arriba, izquierda, derecha y abajo), 4 el interruptor de
  prueba, 5 la moneda 1, 7 la moneda 2; `IN1` (0x5040): bits 0-3 la palanca 2 (arriba, izquierda, derecha y abajo), 4 el botón del jugador
  1, 5 Start 1, 6 Start 2, 7 el botón del jugador 2. Sin tocar nada se lee 0xFF y 0xFF.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la
  tiene cerrada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `eyesrun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 4000 400
- color main 4400 400
- ram main 4c00 400
- ram_sin_pila main 4c00 300

La pila anduvo entre 0x4FDB y 0x4FF1 en 3000 fotogramas de partida (`eyesrun --pila`). `ram_sin_pila` deja fuera 0x4F00-0x4FFF, que son ella y los sprites. La posición de los
sprites y los registros del sonido solo se escriben: van como eventos.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) | MIT (retrorecomp, mismo titular) | la de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME | MIT (este repo) | MAME 0.289 como referencia |
| Chips de vídeo y de E/S | Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
