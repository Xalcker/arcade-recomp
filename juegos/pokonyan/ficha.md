# Ficha: pokonyan

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

pokonyan

## Sets

Padre: pokonyan — Pokonyan! Balloon (Japan 940322) (1994, Capcom).
Driver en MAME: `capcom/cps1.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| pokonyan | - | 1994 | Capcom | 2 | 3 | Pokonyan! Balloon (Japan 940322) |

### pokonyan (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| xmqq-12f.bin | 131072 | 196297bf | 4724c4ccb755d3d457f5224d4c4ea860664d3b10 | maincpu | 0 | good | - |
| xmqq-12h.bin | 131072 | 2d7ee2e9 | af9f8c346e36b4bd6284913129782187e242aa3f | maincpu | 1 | good | - |
| xmqq-13f.bin | 131072 | 8f6abf26 | e9918abc5ca02c8b3f3b5b2410aedc350dc12ec2 | maincpu | 40000 | good | - |
| xmqq-13h.bin | 131072 | 3fefe432 | 42763c047fd976c9a8fec3a38f2b132b6e2e15a9 | maincpu | 40001 | good | - |
| xmqq-4b.bin | 131072 | 933ab76d | a51536b0ad89e08356cbb500c60099bd2a192a76 | gfx | 0 | good | - |
| xmqq-4a.bin | 131072 | b098e7a9 | c848ddc0e6559dac6ca23d29c12bc65ea19b7dc4 | gfx | 1 | good | - |
| xmqq-9b.bin | 131072 | b66d62d4 | 1be1b89aa24382b4a3d4585b22b83f35b2a27333 | gfx | 2 | good | - |
| xmqq-9a.bin | 131072 | 9c23e40b | 9b5de73c4c6679a53871a45743a60c7cdefc8aaa | gfx | 3 | good | - |
| xmqq-5e.bin | 131072 | 63d06d6f | 364d81aafa4d97e8d709e13b481585f655924254 | gfx | 4 | good | - |
| xmqq-5c.bin | 131072 | e2169bb5 | 2ca3d6eeee27606af0b21c69491c3bfbe1f82ed6 | gfx | 5 | good | - |
| xmqq-8h.bin | 131072 | 113121f5 | d5b3c97e70c3f53d4d68ed56d98e84df59f42073 | gfx | 6 | good | - |
| xmqq-8f.bin | 131072 | beb00e07 | ab0264cb98fe9d77c5acff86800273ed4bdf2e1f | gfx | 7 | good | - |
| xmqq-5b.bin | 131072 | 05354905 | 6a53c47c9d87f76bf73b8cab540910cdcfcb9133 | gfx | 100000 | good | - |
| xmqq-5a.bin | 131072 | bd40215e | 7350e56ecef8e87cf5a4d4f50231fada6fc5356b | gfx | 100001 | good | - |
| xmqq-10b.bin | 131072 | 9fa773ef | 4f0cf813cfe7fbdf20403cfab81b1c01907eb62f | gfx | 100002 | good | - |
| xmqq-10a.bin | 131072 | 638d4bc7 | fca924ad53ad1d00dc2e70436fd22de81c08115f | gfx | 100003 | good | - |
| xmqq-7e.bin | 131072 | 72c45858 | e1ea89568077739b891c95f57c867c02f6c109ff | gfx | 100004 | good | - |
| xmqq-7c.bin | 131072 | d91cda18 | ef40cb78484355be74d2a08fdd870b49263ab57d | gfx | 100005 | good | - |
| xmqq-9h.bin | 131072 | 3cd8594b | a099428d0f0231f91881beee0bd6a80ba2c3d693 | gfx | 100006 | good | - |
| xmqq-9f.bin | 131072 | 1ec10bed | 139563c41450591b5674d885e3260cb99b206e25 | gfx | 100007 | good | - |
| xmqq-13b.bin | 65536 | 4e8b81a8 | 4a837345223c51d668ec7f4d7460871c00f71482 | audiocpu | 0 | good | - |
| xmqq-12c.bin | 131072 | 71ac69ad | 401fe0294c6b7bc79426ab1922e02a97415cd2ef | oki | 0 | good | - |
| xmqq-13c.bin | 131072 | 71e29699 | 8f19a925bbd47ef965c41af233359a1552c7f8b0 | oki | 20000 | good | - |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 10000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 10 MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son 167680 ciclos (262 líneas de 512 píxeles a 8 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM y lo que se lee donde no hay nada; G2, la E/S. El CPS-B no contesta ninguna identificación (medido; `juegos/pokonyan/src/pokonyan_juego.c`).

  | Direcciones | Qué es |
  |---|---|
  | 0x000000-0x3FFFFF | ROM; lo que no tiene chip se lee como 0 |
  | 0x800000-0x800007 | Entradas de P1 y P2 (joystick y botones 1-3) |
  | 0x800018-0x80001F | Monedas, servicio y Start; interruptores DIP A, B y C |
  | 0x800030-0x800037 | Contadores y bloqueo de monedas |
  | 0x800100-0x80013F | CPS-A (solo escritura) |
  | 0x800140-0x80017F | CPS-B: identificación, multiplicador, botones 4-6 y prioridades; cambia según la placa |
  | 0x800180-0x80018F | Latches de sonido 1 y 2 |
  | 0x900000-0x92FFFF | RAM de vídeo, 192 KiB |
  | 0xFF0000-0xFFFFFF | RAM de trabajo, 64 KiB |

- Vector y nivel de la IRQ de vídeo: **nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x020AA8. Se pide al empezar el vblank (línea 240).

## CPU de sonido y chips

- Zilog Z80 (`audiocpu`, cpu): 3579545 Hz.
- YM2151 OPM (`2151`, audio): 3579545 Hz.
- OKI MSM6295 ADPCM (`oki`, audio): 1000000 Hz.
- Dispositivos según MAME: `m68000`, `z80`, `generic_latch_8`, `generic_latch_8`, `ym2151`, `okim6295`.
- Mapa de memoria de la CPU de sonido y de los chips: el de la placa común, `placas/cps1/src/cps1_sonido.h`.

  | Direcciones del Z80 | Qué es |
  |---|---|
  | 0x0000-0x7FFF | ROM (primeros 32 KiB del programa) |
  | 0x8000-0xBFFF | Banco de ROM, dos bancos de 16 KiB |
  | 0xD000-0xD7FF | RAM, 2 KiB |
  | 0xF000-0xF001 | YM2151 |
  | 0xF002 | OKI MSM6295 |
  | 0xF004 | Selección de banco |
  | 0xF006 | Pin 7 del OKI |
  | 0xF008 | Latch 1 (comando del 68000) |
  | 0xF00A | Latch 2 |

## Vídeo

- Pantalla `screen`: raster, 384x224 visibles, rotación 0, 59.637405 Hz.
- Reloj de píxel 8000000 Hz; total 512x262; horizontal visible 64 a 448, vertical visible 16 a 240.
- Línea en la que se pide la IRQ de vídeo: 240, el inicio del vblank, como en los demás juegos de la placa. El volcado igual al de MAME (G2) lo confirma en este.
- IRQ de nivel 2 en la línea 240, hasta que la CPU la atiende.
- Sin perro guardián.

## Almacenamiento

- Sin EEPROM ni NVRAM según MAME.
- Imagen de fábrica: no aplica (el set no trae EEPROM ni NVRAM).
- Interruptores como los lee el 68000 por omisión (byte alto de 0x80001A, 0x80001C y 0x80001E, medidos en MAME): A 0xBE, B 0xFB y C 0xFF.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `pokonyan`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 03 | Coinage | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 03 2 Coins/1 Credit; 02* 1 Coin/1 Credit | - |
  | DSWA | 04 | Unused | 04* Off; 00 On | - |
  | DSWA | 08 | Unused | 08* Off; 00 On | - |
  | DSWA | 10 | Unused | 10* Off; 00 On | - |
  | DSWA | 20 | Unused | 20* Off; 00 On | - |
  | DSWA | 40 | Unknown | 40 Off; 00* On | - |
  | DSWA | 80 | Unused | 80* Off; 00 On | - |
  | DSWB | 03 | Demo Sounds | 00 Off; 01 Every 4; 02 Every 2; 03* On | - |
  | DSWB | 04 | Prize Mode | 00* Not Used; 04 Used | - |
  | DSWB | 08 | Credit Mode | 08* Off; 00 On | - |
  | DSWB | 10 | Max Stage | 00 2; 10* 3 | - |
  | DSWB | 20 | Card Check | 20* Off; 00 On | - |
  | DSWB | 40 | Unused | 40* Off; 00 On | - |
  | DSWB | 80 | Unused | 00 1.0 sec; 80* 1.2 sec | - |
  | DSWC | 01 | Unknown | 01* Off; 00 On | - |
  | DSWC | 02 | Body Check | 02* Off; 00 On | - |
  | DSWC | 04 | Unknown | 04* Off; 00 On | - |
  | DSWC | 08 | Screen Stop | 08* Off; 00 On | - |
  | DSWC | 10 | Flip Screen | 10* Off; 00 On | - |
  | DSWC | 20 | Unknown | 20* Off; 00 On | - |
  | DSWC | 40 | Unknown | 40* Off; 00 On | - |
  | DSWC | 80 | Service Mode | 80* Off; 00 On | - |
  | IN0 | 40 | Service Mode | 40* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 8 vías, 3 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al terminar un fotograma y el juego la ve desde el vblank siguiente (`pokonyanrun` hace lo mismo).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el juego la tiene enmascarada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `pokonyanrun`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main ff0000 10000
- video main 900000 30000
- zram audio d000 800
- ram_baja_sin_pila main ff0000 8190
- ram_alta_sin_pila main ff8290 7d70

La pila de supervisor nace en 0xFF8290 y no bajó de 0xFF8236 en 3000 fotogramas de partida. Se deja fuera 0xFF8190-0xFF828F: lo que guarda
depende de la instrucción exacta en la que llega la IRQ. Las de usuario anduvieron entre 0xFF834C y 0xFF8A90.

La RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo
que el Z80 escribe en 0xF000-0xF00F.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`) | MIT | la de su `PROCEDENCIA.md` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios | MIT | la de su `PROCEDENCIA.md` |
| YM2151 OPM | `nucleos/ym2151` (port a C de ymfm, de Aaron Giles) | BSD-3-Clause | la de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | `nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME | BSD-3-Clause (la de MAME) | la de su `PROCEDENCIA.md` |
| Chips de vídeo y de E/S | `placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de este juego (`src/pokonyan_juego.c`) se midieron en MAME, sin leer su código | BSD-3-Clause (la de MAME) y MIT | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM | MIT | este repo |
