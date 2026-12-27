# Ficha: unsquad

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

unsquad

## Sets

Padre: unsquad — U.N. Squadron (USA) (1989, Capcom).
Driver en MAME: `capcom/cps1.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| unsquad | - | 1989 | Capcom | 2 | 3 | U.N. Squadron (USA) |
| area88 | unsquad | 1989 | Capcom | 2 | 3 | Area 88 (Japan) |

### unsquad (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| aru_30.11f | 131072 | 24d8f88d | 9c39aa1140e92307d6d9c0ca198003282bf78c78 | maincpu | 0 | good | - |
| aru_35.11h | 131072 | 8b954b59 | 33114f1417d48f60c6da3e14a094be7c0f0fd979 | maincpu | 1 | good | - |
| aru_31.12f | 131072 | 33e9694b | 90db3052ac2ff859ede8473dd13e0f5be148590c | maincpu | 40000 | good | - |
| aru_36.12h | 131072 | 7cc8fb9e | f70118d1a368fd4795d9953c55d283305d1f9630 | maincpu | 40001 | good | - |
| ar-32m.8h | 524288 | ae1d7fb0 | bb51e77574db5e2d807c4ca8e85a5d9661f5d3b3 | maincpu | 80000 | good | - |
| ar-5m.7a | 524288 | bf4575d8 | 1b268e1698be8ff9c16f80f7b9081b6be9f72601 | gfx | 0 | good | - |
| ar-7m.9a | 524288 | a02945f4 | ff35cdbd6c1e43b16a906f68e416559cb3d5746b | gfx | 2 | good | - |
| ar-1m.3a | 524288 | 5965ca8d | 49abf80fc012a7f73306139a2871aeac7fd6a3d0 | gfx | 4 | good | - |
| ar-3m.5a | 524288 | ac6db17d | 78eef9ba6a392859f70467f6d7cb5aa91964abed | gfx | 6 | good | - |
| ar_09.12b | 65536 | f3dd1367 | 09eef72e862ac6b1a5cce5a45938b45bf4e456ad | audiocpu | 0 | good | - |
| aru_18.11c | 131072 | 584b43a9 | 7820815c8c67d484baf2fdad7e55d8c14b98b860 | oki | 0 | good | - |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | - |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | - |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | - |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | - |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | - |
| ar24b.1a | 279 | 09a51271 | 147f53f426f258ad127157967fa59d4098e5ed16 | bboardplds | 0 | good | - |
| lwio.11e | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | - |

### area88 (clon de unsquad)

Area 88 (Japan)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| ar_36.12f | 131072 | 65030392 | d9dea5cfde28345716b0e519ee033c475be0454b | maincpu | 0 | good | - |
| ar_42.12h | 131072 | c48170de | e968522dbdd217dd8e4cd6aaeaef801c63488c1d | maincpu | 1 | good | - |
| ar_37.13f | 131072 | 33e9694b | 90db3052ac2ff859ede8473dd13e0f5be148590c | maincpu | 40000 | good | aru_31.12f |
| ar_43.13h | 131072 | 7cc8fb9e | f70118d1a368fd4795d9953c55d283305d1f9630 | maincpu | 40001 | good | aru_36.12h |
| ar_34.10f | 131072 | f6e80386 | 462c1e9981b733df03e4d084df2d1fc58cf2022c | maincpu | 80000 | good | - |
| ar_40.10h | 131072 | be36c145 | 9ada7ac7361ff8871e2ae61f75e4e5d98936cdc3 | maincpu | 80001 | good | - |
| ar_35.11f | 131072 | 86d98ff3 | 18137974fb7812b45f0d93e584ed14d0af2e6a3e | maincpu | c0000 | good | - |
| ar_41.11h | 131072 | 758893d3 | 1245bfd35b0f12bd701cd28c9ce2e85e166a4de2 | maincpu | c0001 | good | - |
| ar_09.4b | 131072 | db9376f8 | 501fc5543c66509f8fc1075c128fb01606ced2ad | gfx | 0 | good | - |
| ar_01.4a | 131072 | 392151b4 | ba3c69d852f750b43d8b4b2b58fcb7977cc0e5de | gfx | 1 | good | - |
| ar_13.9b | 131072 | 81436481 | 85ceba63382959f7084bacb6aedcef80ddd8ad6b | gfx | 2 | good | - |
| ar_05.9a | 131072 | e246ed9f | aaaad5c81bf7c4ec4b2339fd8f0364096c86e903 | gfx | 3 | good | - |
| ar_24.5e | 131072 | 9cd6e2a3 | 186e756af496b0fb5b65cf7a106fe32c78d542c9 | gfx | 4 | good | - |
| ar_17.5c | 131072 | 0b8e0df4 | ac8ab79e7237b72df9f42292a0c58aa56effe3a1 | gfx | 5 | good | - |
| ar_38.8h | 131072 | 8b9e75b9 | eeeaa8f84167f7e8127b90318f052fe5e00c36ac | gfx | 6 | good | - |
| ar_32.8f | 131072 | db6acdcf | 5842e29a0e29b4869b2c34a5f47f64c1a1f4609a | gfx | 7 | good | - |
| ar_10.5b | 131072 | 4219b622 | ecfc47687b466893b9c8587224830d600c754d17 | gfx | 100000 | good | - |
| ar_02.5a | 131072 | bac5dec5 | e69f5c4e5c07db46f088d3eabfd394e7d639fea0 | gfx | 100001 | good | - |
| ar_14.10b | 131072 | e6bae179 | 31af958dedce5fcc1a7c159f96af4a3a1a4651fb | gfx | 100002 | good | - |
| ar_06.10a | 131072 | c8f04223 | c96eba0ce53e8505668dc646344e5b2456d60546 | gfx | 100003 | good | - |
| ar_25.7e | 131072 | 15ccf981 | 2dd7a2d573089aa70b33586d6d9e6b8d816bd28e | gfx | 100004 | good | - |
| ar_18.7c | 131072 | 9336db6a | 1704d6f0de08ed283c26ee0bcbb82a838060fe70 | gfx | 100005 | good | - |
| ar_39.9h | 131072 | 9b8e1363 | f830834305248446235cc6b17b17f7f0dd6baa03 | gfx | 100006 | good | - |
| ar_33.9f | 131072 | 3968f4b5 | 42722c61c4b514b15f1594fdad688375e2c51e71 | gfx | 100007 | good | - |
| ar_23.13c | 65536 | f3dd1367 | 09eef72e862ac6b1a5cce5a45938b45bf4e456ad | audiocpu | 0 | good | ar_09.12b |
| ar_30.12e | 131072 | 584b43a9 | 7820815c8c67d484baf2fdad7e55d8c14b98b860 | oki | 0 | good | aru_18.11c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| ar22b.1a | 279 | f1db9030 | 85a6eefb93e7bf7c7d3980737365a425c5324c08 | bboardplds | 0 | good | - |
| lwio.12c | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | lwio.11e |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 10000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 10 MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son 167680 ciclos (262 líneas de 512 píxeles a 8 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM y lo que se lee donde no hay nada; G2, la E/S. El CPS-B contesta 0x0401 en su registro 0x32 (medido; `juegos/unsquad/src/unsquad_juego.c`).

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

- Vector y nivel de la IRQ de vídeo: **nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x00055A. Se pide al empezar el vblank (línea 240).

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
- Interruptores como los lee el 68000 por omisión (byte alto de 0x80001A, 0x80001C y 0x80001E, medidos en MAME): A 0xFF, B 0xFC y C 0x9F.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `unsquad`, `area88`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 07 | Coin A | 01 4 Coins/1 Credit; 02 3 Coins/1 Credit; 03 2 Coins/1 Credit; 00 2 Coins/1 Credit (1 to continue); 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits | - |
  | DSWA | 38 | Coin B | 08 4 Coins/1 Credit; 10 3 Coins/1 Credit; 18 2 Coins/1 Credit; 00 2 Coins/1 Credit (1 to continue); 38* 1 Coin/1 Credit; 30 1 Coin/2 Credits; 28 1 Coin/3 Credits; 20 1 Coin/4 Credits | - |
  | DSWA | 40 | Unused | 40* Off; 00 On | - |
  | DSWA | 80 | Unused | 80* Off; 00 On | - |
  | DSWB | 07 | Difficulty | 07 0 (Easiest); 06 1; 05 2; 04* 3 (Normal); 03 4; 02 5; 01 6; 00 7 (Hardest) | - |
  | DSWB | 18 | Damage | 10 Small; 18* Normal; 08 Big; 00 Biggest | - |
  | DSWB | 20 | Unused | 20* Off; 00 On | - |
  | DSWB | 40 | Unused | 40* Off; 00 On | - |
  | DSWB | 80 | Unused | 80* Off; 00 On | - |
  | DSWC | 01 | Unused | 01* Off; 00 On | - |
  | DSWC | 02 | Unused | 02* Off; 00 On | - |
  | DSWC | 04 | Free Play | 04* Off; 00 On | - |
  | DSWC | 08 | Freeze | 08* Off; 00 On | - |
  | DSWC | 10 | Flip Screen | 10* Off; 00 On | - |
  | DSWC | 20 | Demo Sounds | 20 Off; 00* On | - |
  | DSWC | 40 | Allow Continue | 40 No; 00* Yes | - |
  | DSWC | 80 | Game Mode | 80* Game; 00 Test | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: sí.
- Control `joy`, 8 vías, 3 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al terminar un fotograma y el juego la ve desde el vblank siguiente (`unsquadrun` hace lo mismo).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el juego la tiene enmascarada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `unsquadrun`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main ff0000 10000
- video main 900000 30000
- zram audio d000 800
- ram_baja_sin_pila main ff0000 d16
- ram_alta_sin_pila main ff0e16 f1ea

La pila de supervisor nace en 0xFF0E16 y no bajó de 0xFF0DBA en 3000 fotogramas de partida. Se deja fuera 0xFF0D16-0xFF0E15: lo que guarda
depende de la instrucción exacta en la que llega la IRQ. Las de usuario anduvieron entre 0xFF0892 y 0xFF0D56.

La RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo
que el Z80 escribe en 0xF000-0xF00F.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`) | MIT | la de su `PROCEDENCIA.md` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios | MIT | la de su `PROCEDENCIA.md` |
| YM2151 OPM | `nucleos/ym2151` (port a C de ymfm, de Aaron Giles) | BSD-3-Clause | la de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | `nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME | BSD-3-Clause (la de MAME) | la de su `PROCEDENCIA.md` |
| Chips de vídeo y de E/S | `placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de este juego (`src/unsquad_juego.c`) se midieron en MAME, sin leer su código | BSD-3-Clause (la de MAME) y MIT | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM | MIT | este repo |
