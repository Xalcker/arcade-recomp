# Ficha: nemo

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

nemo

## Sets

Padre: nemo — Nemo (World 901130) (1990, Capcom).
Driver en MAME: `capcom/cps1.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| nemo | - | 1990 | Capcom | 2 | 3 | Nemo (World 901130) |
| nemoj | nemo | 1990 | Capcom | 2 | 3 | Nemo (Japan 901120, 88622B-3 ROM board) |
| nemoja | nemo | 1990 | Capcom | 2 | 3 | Nemo (Japan 901120, 89625B-1 ROM board) |
| nemor1 | nemo | 1990 | Capcom | 2 | 3 | Nemo (World 901109) |

### nemo (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| nme_30a.11f | 131072 | d2c03e56 | df468e3b5deba01a6825b742f1cc87bfb26c1981 | maincpu | 0 | good | - |
| nme_35a.11h | 131072 | 5fd31661 | 12f92a7255e8cae6975452db956670cf72d51768 | maincpu | 1 | good | - |
| nme_31a.12f | 131072 | b2bd4f6f | 82a59b5f36cb4c23dca05297e2a643842fc12609 | maincpu | 40000 | good | - |
| nme_36a.12h | 131072 | ee9450e3 | a5454268ef58533e71fe07167b4c3fd263363f77 | maincpu | 40001 | good | - |
| nm-32m.8h | 524288 | d6d1add3 | 61c3013d322dbb7622cca032adcd020ba318e885 | maincpu | 80000 | good | - |
| nm-5m.7a | 524288 | 487b8747 | f14339b02b8f7ec2002632349e88fed4afc30050 | gfx | 0 | good | - |
| nm-7m.9a | 524288 | 203dc8c6 | d52577500e822b89904d1510d559f8575c2aaa78 | gfx | 2 | good | - |
| nm-1m.3a | 524288 | 9e878024 | 9a5ce3a6a7952a8954d0709b9473db9253793d70 | gfx | 4 | good | - |
| nm-3m.5a | 524288 | bb01e6b6 | 3883e28f721d0278b2f4f877a804e95ee14f53e4 | gfx | 6 | good | - |
| nme_09.12b | 65536 | 0f4b0581 | 2e5a2885149c632abfaf4292a1bf032c13c8da6c | audiocpu | 0 | good | - |
| nme_18.11c | 131072 | bab333d4 | c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa | oki | 0 | good | - |
| nme_19.12c | 131072 | 2650a0a8 | e9e8cc1b27a2cb3e87124061fabcf42982f0611f | oki | 20000 | good | - |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | - |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | - |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | - |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | - |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | - |
| nm24b.1a | 279 | 7b25bac6 | fa0083c59c8d6da07798cb3a4fc25d388065b7cd | bboardplds | 0 | good | - |
| iob1.11e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | - |

### nemoj (clon de nemo)

Nemo (Japan 901120, 88622B-3 ROM board)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| nmj_36a.12f | 131072 | daeceabb | ebd44922be9d07a3d3411af52edee8a60cb11dad | maincpu | 0 | good | - |
| nmj_42a.12h | 131072 | 55024740 | 4bacbd191bb435de5dc548ac7fa16ed286bd2d3b | maincpu | 1 | good | - |
| nmj_37a.13f | 131072 | 619068b6 | 2507c6f77a06a80f913c848dcb6816bcbf4bba8a | maincpu | 40000 | good | - |
| nmj_43a.13h | 131072 | a948a53b | 65c2abf321cf8b171bbfbb51ed57bc99eb552ca9 | maincpu | 40001 | good | - |
| nmj_34.10f | 131072 | 5737feed | 2635715cc21381e9f0a4ae4227eb5896886ee3e2 | maincpu | 80000 | good | - |
| nmj_40.10h | 131072 | 8a4099f3 | d1af73d8992aa9ef6dcd729675a2fbea8c290311 | maincpu | 80001 | good | - |
| nmj_35.11f | 131072 | bd11a7f8 | 1c09db7cbd132866d4f08720cdd60707069f8580 | maincpu | c0000 | good | - |
| nmj_41.11h | 131072 | 6309603d | 51bee785ddb87340ad56960ad816c0513bc93eb8 | maincpu | c0001 | good | - |
| nmj_09.4b | 131072 | 9d60d286 | 69ea9d584d735c3629e1c017cbd966df264e4324 | gfx | 0 | good | - |
| nmj_01.4a | 131072 | 8a83f7c4 | ef24f47517d22dfecd3e6b5ef76e38073f6b81ba | gfx | 1 | good | - |
| nmj_13.9b | 131072 | a4909fe0 | 6b1a0e8c2bd2979f7fcc363a86de28d3e365709c | gfx | 2 | good | - |
| nmj_05.9a | 131072 | 16db1e61 | 76ff93edd4d40a2527744585a87052a3fc0c77f6 | gfx | 3 | good | - |
| nmj_24.5e | 131072 | 3312c648 | 9e4f584fa360de16d42d65619dbe9426d4322c00 | gfx | 4 | good | - |
| nmj_17.5c | 131072 | ccfc50e2 | a238f050d11e925b1c0037bb860289ab746b7039 | gfx | 5 | good | - |
| nmj_38.8h | 131072 | ae98a997 | d2d499395e43aa85d9098966d04fde6bd055900b | gfx | 6 | good | - |
| nmj_32.8f | 131072 | b3704dde | d107fecb45f34e877faabffcdaba437935754906 | gfx | 7 | good | - |
| nmj_10.5b | 131072 | 33c1388c | cd1ec3e8d6d2b5a65648c749426ec4e254f93d8c | gfx | 100000 | good | - |
| nmj_02.5a | 131072 | 84c69469 | 700cf7be644056b1dbc5d8bed37caf6383a81cfe | gfx | 100001 | good | - |
| nmj_14.10b | 131072 | 66612270 | 0c996571459ac44d5ca5683bdcb6a6f08dd83480 | gfx | 100002 | good | - |
| nmj_06.10a | 131072 | 8b9bcf95 | e03c6dc4946a37bdab68d929722b1e10a2aca31a | gfx | 100003 | good | - |
| nmj_25.7e | 131072 | acfc84d2 | 4cd9f3bc32ef62cb3b414de68db34f950d10f406 | gfx | 100004 | good | - |
| nmj_18.7c | 131072 | 4347deed | fdd9b3f1ddad42464dcc7298e5b740ffe1622343 | gfx | 100005 | good | - |
| nmj_39.9h | 131072 | 6a274ecd | 66259fd6e71cfdb618c189b7f18749a996aacfdf | gfx | 100006 | good | - |
| nmj_33.9f | 131072 | c469dc74 | d06956eef5f9b31779f218d597a1a504c1e16bad | gfx | 100007 | good | - |
| nmj_23.13b | 65536 | 8d3c5a42 | cc7477da80f3d08cf014379318e39cb75b5d3205 | audiocpu | 0 | good | - |
| nmj_30.12c | 131072 | bab333d4 | c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa | oki | 0 | good | nme_18.11c |
| nmj_31.13c | 131072 | 2650a0a8 | e9e8cc1b27a2cb3e87124061fabcf42982f0611f | oki | 20000 | good | nme_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| nm22b.1a | 279 | 378881e1 | 0359a5936be87d38913a0fb881269685b6cab31c | bboardplds | 0 | good | - |
| lwio.12c | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | - |

### nemoja (clon de nemo)

Nemo (Japan 901120, 89625B-1 ROM board)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| nmj_36a.12f | 131072 | daeceabb | ebd44922be9d07a3d3411af52edee8a60cb11dad | maincpu | 0 | good | - |
| nmj_42a.12h | 131072 | 55024740 | 4bacbd191bb435de5dc548ac7fa16ed286bd2d3b | maincpu | 1 | good | - |
| nmj_37a.13f | 131072 | 619068b6 | 2507c6f77a06a80f913c848dcb6816bcbf4bba8a | maincpu | 40000 | good | - |
| nmj_43a.13h | 131072 | a948a53b | 65c2abf321cf8b171bbfbb51ed57bc99eb552ca9 | maincpu | 40001 | good | - |
| nm_34.10f | 131072 | 5737feed | 2635715cc21381e9f0a4ae4227eb5896886ee3e2 | maincpu | 80000 | good | - |
| nm_40.10h | 131072 | 8a4099f3 | d1af73d8992aa9ef6dcd729675a2fbea8c290311 | maincpu | 80001 | good | - |
| nm_35.11f | 131072 | bd11a7f8 | 1c09db7cbd132866d4f08720cdd60707069f8580 | maincpu | c0000 | good | - |
| nm_41.11h | 131072 | 6309603d | 51bee785ddb87340ad56960ad816c0513bc93eb8 | maincpu | c0001 | good | - |
| nm_09.4b | 131072 | 9d60d286 | 69ea9d584d735c3629e1c017cbd966df264e4324 | gfx | 0 | good | - |
| nm_01.4a | 131072 | 8a83f7c4 | ef24f47517d22dfecd3e6b5ef76e38073f6b81ba | gfx | 1 | good | - |
| nm_13.9b | 131072 | a4909fe0 | 6b1a0e8c2bd2979f7fcc363a86de28d3e365709c | gfx | 2 | good | - |
| nm_05.9a | 131072 | 16db1e61 | 76ff93edd4d40a2527744585a87052a3fc0c77f6 | gfx | 3 | good | - |
| nm_24.5e | 131072 | 3312c648 | 9e4f584fa360de16d42d65619dbe9426d4322c00 | gfx | 4 | good | - |
| nm_17.5c | 131072 | ccfc50e2 | a238f050d11e925b1c0037bb860289ab746b7039 | gfx | 5 | good | - |
| nm_38.8h | 131072 | ae98a997 | d2d499395e43aa85d9098966d04fde6bd055900b | gfx | 6 | good | - |
| nm_32.8f | 131072 | b3704dde | d107fecb45f34e877faabffcdaba437935754906 | gfx | 7 | good | - |
| nm_10.5b | 131072 | 33c1388c | cd1ec3e8d6d2b5a65648c749426ec4e254f93d8c | gfx | 100000 | good | - |
| nm_02.5a | 131072 | 84c69469 | 700cf7be644056b1dbc5d8bed37caf6383a81cfe | gfx | 100001 | good | - |
| nm_14.10b | 131072 | 66612270 | 0c996571459ac44d5ca5683bdcb6a6f08dd83480 | gfx | 100002 | good | - |
| nm_06.10a | 131072 | 8b9bcf95 | e03c6dc4946a37bdab68d929722b1e10a2aca31a | gfx | 100003 | good | - |
| nm_25.7e | 131072 | acfc84d2 | 4cd9f3bc32ef62cb3b414de68db34f950d10f406 | gfx | 100004 | good | - |
| nm_18.7c | 131072 | 4347deed | fdd9b3f1ddad42464dcc7298e5b740ffe1622343 | gfx | 100005 | good | - |
| nm_39.9h | 131072 | 6a274ecd | 66259fd6e71cfdb618c189b7f18749a996aacfdf | gfx | 100006 | good | - |
| nm_33.9f | 131072 | c469dc74 | d06956eef5f9b31779f218d597a1a504c1e16bad | gfx | 100007 | good | - |
| nm_23.13b | 65536 | 8d3c5a42 | cc7477da80f3d08cf014379318e39cb75b5d3205 | audiocpu | 0 | good | - |
| nm_30.12c | 131072 | bab333d4 | c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa | oki | 0 | good | nme_18.11c |
| nm_31.13c | 131072 | 2650a0a8 | e9e8cc1b27a2cb3e87124061fabcf42982f0611f | oki | 20000 | good | nme_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| nm22b.1a | 279 | 378881e1 | 0359a5936be87d38913a0fb881269685b6cab31c | bboardplds | 0 | good | - |
| iob1.12e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.11e |

### nemor1 (clon de nemo)

Nemo (World 901109)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| nme_30.11f | 131072 | 71b333db | 8bd8b62d8fef2ad9d2788ccf46e89da953e5817c | maincpu | 0 | good | - |
| nme_35.11h | 131072 | d153bc18 | 2b4a9a50081d403a6485b7311e179a31b659b74d | maincpu | 1 | good | - |
| nme_31.12f | 131072 | 7e83dbd2 | d4c7e3786faab4dd9ded3c1a8f6fea114d423e64 | maincpu | 40000 | good | - |
| nme_36.12h | 131072 | 6aeeec81 | d7dce52d0f2225d844d852d2c3e81a48cb53a43d | maincpu | 40001 | good | - |
| nm-32m.8h | 524288 | d6d1add3 | 61c3013d322dbb7622cca032adcd020ba318e885 | maincpu | 80000 | good | nm-32m.8h |
| nm-5m.7a | 524288 | 487b8747 | f14339b02b8f7ec2002632349e88fed4afc30050 | gfx | 0 | good | nm-5m.7a |
| nm-7m.9a | 524288 | 203dc8c6 | d52577500e822b89904d1510d559f8575c2aaa78 | gfx | 2 | good | nm-7m.9a |
| nm-1m.3a | 524288 | 9e878024 | 9a5ce3a6a7952a8954d0709b9473db9253793d70 | gfx | 4 | good | nm-1m.3a |
| nm-3m.5a | 524288 | bb01e6b6 | 3883e28f721d0278b2f4f877a804e95ee14f53e4 | gfx | 6 | good | nm-3m.5a |
| nme_09.12b | 65536 | 0f4b0581 | 2e5a2885149c632abfaf4292a1bf032c13c8da6c | audiocpu | 0 | good | nme_09.12b |
| nme_18.11c | 131072 | bab333d4 | c1d0fb61ec46f17eb7edf69e1ad5ac91b5d51daa | oki | 0 | good | nme_18.11c |
| nme_19.12c | 131072 | 2650a0a8 | e9e8cc1b27a2cb3e87124061fabcf42982f0611f | oki | 20000 | good | nme_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| nm24b.1a | 279 | 7b25bac6 | fa0083c59c8d6da07798cb3a4fc25d388065b7cd | bboardplds | 0 | good | nm24b.1a |
| iob1.11e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.11e |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 10000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 10 MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son 167680 ciclos (262 líneas de 512 píxeles a 8 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM y lo que se lee donde no hay nada; G2, la E/S. El CPS-B contesta 0x0405 en su registro 0x0E (medido; `juegos/nemo/src/nemo_juego.c`).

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

- Vector y nivel de la IRQ de vídeo: **nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x000CCA. Se pide al empezar el vblank (línea 240).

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

  `nemo`, `nemoj`, `nemoja`, `nemor1`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 07 | Coin A | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 02 2 Coins/1 Credit; 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits; 03 1 Coin/6 Credits | - |
  | DSWA | 38 | Coin B | 00 4 Coins/1 Credit; 08 3 Coins/1 Credit; 10 2 Coins/1 Credit; 38* 1 Coin/1 Credit; 30 1 Coin/2 Credits; 28 1 Coin/3 Credits; 20 1 Coin/4 Credits; 18 1 Coin/6 Credits | - |
  | DSWA | 40 | 2 Coins to Start, 1 to Continue | 40* Off; 00 On | - |
  | DSWA | 80 | Unused | 80* Off; 00 On | - |
  | DSWB | 07 | Difficulty | 07 0 (Easiest); 06 1; 05 2; 04* 3 (Normal); 03 4; 02 5; 01 6; 00 7 (Hardest) | - |
  | DSWB | 18 | Life Bar | 00 Minimum; 18* Medium; 08 Maximum | - |
  | DSWB | 20 | Unused | 20* Off; 00 On | - |
  | DSWB | 40 | Unused | 40* Off; 00 On | - |
  | DSWB | 80 | Unused | 80* Off; 00 On | - |
  | DSWC | 03 | Lives | 02 1; 03* 2; 01 3; 00 4 | - |
  | DSWC | 04 | Free Play | 04* Off; 00 On | - |
  | DSWC | 08 | Freeze | 08* Off; 00 On | - |
  | DSWC | 10 | Flip Screen | 10* Off; 00 On | - |
  | DSWC | 20 | Demo Sounds | 20 Off; 00* On | - |
  | DSWC | 40 | Allow Continue | 40 No; 00* Yes | - |
  | DSWC | 80 | Game Mode | 80* Game; 00 Test | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: sí.
- Control `joy`, 8 vías, 3 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al terminar un fotograma y el juego la ve desde el vblank siguiente (`nemorun` hace lo mismo).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el juego la tiene enmascarada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `nemorun`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main ff0000 10000
- video main 900000 30000
- zram audio d000 800
- ram_baja_sin_pila main ff0000 ff00

La pila de supervisor nace en 0x1000000 y no bajó de 0xFFFFA6 en 3000 fotogramas de partida. Se deja fuera 0xFFFF00-0xFFFFFF: lo que guarda
depende de la instrucción exacta en la que llega la IRQ. Las de usuario anduvieron entre 0xFF029E y 0xFF07E2.

La RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo
que el Z80 escribe en 0xF000-0xF00F.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`) | MIT | la de su `PROCEDENCIA.md` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios | MIT | la de su `PROCEDENCIA.md` |
| YM2151 OPM | `nucleos/ym2151` (port a C de ymfm, de Aaron Giles) | BSD-3-Clause | la de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | `nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME | BSD-3-Clause (la de MAME) | la de su `PROCEDENCIA.md` |
| Chips de vídeo y de E/S | `placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de este juego (`src/nemo_juego.c`) se midieron en MAME, sin leer su código | BSD-3-Clause (la de MAME) y MIT | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM | MIT | este repo |
