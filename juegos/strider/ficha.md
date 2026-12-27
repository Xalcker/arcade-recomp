# Ficha: strider

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

strider

## Sets

Padre: strider — Strider (USA, B-Board 89624B-2) (1989, Capcom).
Driver en MAME: `capcom/cps1.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| strider | - | 1989 | Capcom | 2 | 3 | Strider (USA, B-Board 89624B-2) |
| striderj | strider | 1989 | Capcom | 2 | 3 | Strider Hiryu (Japan) |
| striderua | strider | 1989 | Capcom | 2 | 3 | Strider (USA, B-Board 89624B-3) |
| strideruc | strider | 1989 | bootleg (Capcom) | 2 | 3 | Strider (USA, B-Board 90629B-3, buggy Street Fighter II conversion) |

### strider (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 30.11f | 131072 | da997474 | 3e4ac98f9a6967d61899281b31c7de779723397b | maincpu | 0 | good | - |
| 35.11h | 131072 | 5463aaa3 | e2d07ec2d818e9a2e2d7a77ff0309ae4011c0083 | maincpu | 1 | good | - |
| 31.12f | 131072 | d20786db | c9c75488e6bb37cfd0d56073faf87ff5713bc9a0 | maincpu | 40000 | good | - |
| 36.12h | 131072 | 21aa2863 | 446dc9280630318deb423531210a4eedfb4adfa6 | maincpu | 40001 | good | - |
| st-14.8h | 524288 | 9b3cfc08 | a7d7f270a097437affa845d80bed82a1fa874878 | maincpu | 80000 | good | - |
| st-2.8a | 524288 | 4eee9aea | 5e619fd5f3f1181e32a8fd9dbb4661d74ff8a484 | gfx | 0 | good | - |
| st-11.10a | 524288 | 2d7f21e4 | 593cec513de40ff802084d54313bb25a4561e25d | gfx | 2 | good | - |
| st-5.4a | 524288 | 7705aa46 | 6cbfa30b2852fd117d117beefba434ce41d24c2f | gfx | 4 | good | - |
| st-9.6a | 524288 | 5b18b722 | cf71c62348ca6b404279e87a6686cb3a842eb381 | gfx | 6 | good | - |
| st-1.7a | 524288 | 005f000b | e6f65af7cc3295be9efaaded352e7ae6320b4133 | gfx | 200000 | good | - |
| st-10.9a | 524288 | b9441519 | bb0926dc484dae4f64c5e5a6bce20afdc7aeba55 | gfx | 200002 | good | - |
| st-4.3a | 524288 | b7d04e8b | 5c5a079baa694927c33d0e0c23e5ff09d6c9d985 | gfx | 200004 | good | - |
| st-8.5a | 524288 | 6b4713b4 | 759b8b1fc7a5c4b00d74a27c2dd11667db44b09e | gfx | 200006 | good | - |
| 09.12b | 65536 | 2ed403bc | 4ce863ea40d789db5a7cfce91d2c7c720deb9be5 | audiocpu | 0 | good | - |
| 18.11c | 131072 | 4386bc80 | fb2b261995aeacfa13e7ee40b1a973dfb178f015 | oki | 0 | good | - |
| 19.12c | 131072 | 444536d7 | a14f5de2f6b5b29ae5161dca1f8c08c566301a91 | oki | 20000 | good | - |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | - |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | - |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | - |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | - |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | - |
| st24m1.1a | 279 | a80d357e | 4cb79c99c62c8300e694f4cd26f41dab7818f17f | bboardplds | 0 | good | - |
| lwio.11e | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | - |

### striderj (clon de strider)

Strider Hiryu (Japan)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| sth_36.12f | 131072 | 53c7b006 | 30daa256a32b209b907e5d916a82068017862a01 | maincpu | 0 | good | - |
| sth_42.12h | 131072 | 4037f65f | 490b9fb15f80772316101ea15e61ab32f42feaec | maincpu | 1 | good | - |
| sth_37.13f | 131072 | 80e8877d | 806a62c03007efe6d58fb24dac467d4fc39bb96a | maincpu | 40000 | good | - |
| sth_43.13h | 131072 | 6b3fa466 | 6a3c9bd491eecf864971f7fdf02d01112d5ef7dd | maincpu | 40001 | good | - |
| sth_34.10f | 131072 | bea770b5 | b1d3111c8878708b6d0589d6bdfd3b380842d98b | maincpu | 80000 | good | - |
| sth_40.10h | 131072 | 43b922dc | 441c932080ae2b19e3834e7173d46be2e8762119 | maincpu | 80001 | good | - |
| sth_35.11f | 131072 | 5cc429da | 1d3593444d556fcb7b209ef254b7733cb32dc502 | maincpu | c0000 | good | - |
| sth_41.11h | 131072 | 50af457f | fb7248e41c09f137c929a2bd9ef17591f48b7009 | maincpu | c0001 | good | - |
| sth_09.4b | 131072 | 1ef6bfbd | 5e66168e2526b4b4569d9dabacd5602181b23874 | gfx | 0 | good | - |
| sth_01.4a | 131072 | 1e21b0c1 | 2ac543dccefa7e2438d7eb53cdf2e6aff09c735b | gfx | 1 | good | - |
| sth_13.9b | 131072 | 063263ae | 38ea256f9a0f3fd6786d21c8b540030b73742971 | gfx | 2 | good | - |
| sth_05.9a | 131072 | ec9f8714 | 8eb2b92ad576849b8049f9c90b850f74c2a5cba2 | gfx | 3 | good | - |
| sth_24.5e | 131072 | 6356f4d2 | 8d6786e07dba3e59a609c1a13be8685e4fdb8879 | gfx | 4 | good | - |
| sth_17.5c | 131072 | b4f73d86 | 0ffbcc93ce7eadfd29255a15bc5cbd6e24f98759 | gfx | 5 | good | - |
| sth_38.8h | 131072 | ee5abfc2 | 1c162bc09991f1082b4d9d22fbce13f2c08e0ceb | gfx | 6 | good | - |
| sth_32.8f | 131072 | 44a206a3 | 67ec4b9cf3ff181c8c4c4751a1d2e8ee8e56278a | gfx | 7 | good | - |
| sth_10.5b | 131072 | df3dd3bc | 648218f94ecda25873103ac4e2d7132c79f1c5b2 | gfx | 100000 | good | - |
| sth_02.5a | 131072 | c75f9ea0 | e9268bfa6f5254935fda726ab4b5d9acb0f1942a | gfx | 100001 | good | - |
| sth_14.10b | 131072 | 6c03e19d | 83f892df551ea79534288643b07613a3c595d526 | gfx | 100002 | good | - |
| sth_06.10a | 131072 | d84f5478 | c3812056ff2563a43d11746ec8327700f370a053 | gfx | 100003 | good | - |
| sth_25.7e | 131072 | 921e506a | fd2b5e2121c2adedcb0325b4159273506dab27e8 | gfx | 100004 | good | - |
| sth_18.7c | 131072 | 5b318956 | b1415472bf45787219b3b7680057910b210d57f5 | gfx | 100005 | good | - |
| sth_39.9h | 131072 | 9321d6aa | acec3c880d29692cf010540c120b9092d7dd8ce9 | gfx | 100006 | good | - |
| sth_33.9f | 131072 | b47ddfc7 | 12388c37abdde85d63305f86244fc3c07f8b6b0c | gfx | 100007 | good | - |
| sth_11.7b | 131072 | 2484f241 | 28c48526ec2577119cc3207e92138749124b5959 | gfx | 200000 | good | - |
| sth_03.7a | 131072 | aaa07245 | 64a1b75b7613c1949eee6f9ba865dbdd7ec34413 | gfx | 200001 | good | - |
| sth_15.11b | 131072 | e415d943 | 12069d02d3a6afa9241222b48420daaf97874271 | gfx | 200002 | good | - |
| sth_07.11a | 131072 | 97d072d2 | fb0e10464a878ec6c0f3e6c6ddb0ea542bfb87a8 | gfx | 200003 | good | - |
| sth_26.8e | 131072 | 0ebfcb02 | a7238e1c76dbc2de1b7ae0d2cc532170cd1ab6c2 | gfx | 200004 | good | - |
| sth_19.8c | 131072 | 257ce683 | 762f22b5ba24864d69dda303310a310d8dbfcc1c | gfx | 200005 | good | - |
| sth_28.10e | 131072 | 98ac8cd1 | 53dbe418d5cb7af5ef4be91e5e6bcd4474d2fdfe | gfx | 200006 | good | - |
| sth_21.10c | 131072 | 538d9423 | 418ea54d6582723d3e568364787862a6df2d1523 | gfx | 200007 | good | - |
| sth_12.8b | 131072 | f670a477 | de5154ca093a9e5f9adb836d9a933d14e939180d | gfx | 300000 | good | - |
| sth_04.8a | 131072 | 853d3e01 | 422cc9f539e79c2a9b3bda47eb1fc714d79838d1 | gfx | 300001 | good | - |
| sth_16.12b | 131072 | 4092019f | 2173e72a8325d12da70666bdc279409b23fb7024 | gfx | 300002 | good | - |
| sth_08.12a | 131072 | 2ce9b4c7 | f267d323c9310433852e3308b36100440bee33d7 | gfx | 300003 | good | - |
| sth_27.9e | 131072 | f82c88d9 | 200bd025800eb20c4a15af17e7c3effbfa6f00fa | gfx | 300004 | good | - |
| sth_20.9c | 131072 | eb584dd4 | aeee39c0fc9f234249253b14de88a8da494b18d0 | gfx | 300005 | good | - |
| sth_29.11e | 131072 | 34ae2997 | 9449eb9c85b7cb4a12aa06cb65a9d849a528e633 | gfx | 300006 | good | - |
| sth_22.11c | 131072 | 78dd9c48 | 35fbf3ca21f56c9899283ba08c89c0faf7a8f717 | gfx | 300007 | good | - |
| sth_23.13c | 65536 | 2ed403bc | 4ce863ea40d789db5a7cfce91d2c7c720deb9be5 | audiocpu | 0 | good | 09.12b |
| sth_30.12e | 131072 | 4386bc80 | fb2b261995aeacfa13e7ee40b1a973dfb178f015 | oki | 0 | good | 18.11c |
| sth_31.13e | 131072 | 444536d7 | a14f5de2f6b5b29ae5161dca1f8c08c566301a91 | oki | 20000 | good | 19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| st22b.1a | 279 | 68fecc55 | 238f6781f972e834f2c6054cfe925ffec579dec3 | bboardplds | 0 | good | - |
| lwio.12c | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | lwio.11e |

### striderua (clon de strider)

Strider (USA, B-Board 89624B-3)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 30.11f | 131072 | 66aec273 | 576b1e9062874e68d68f8725949c151509eb6d56 | maincpu | 0 | good | - |
| 35.11h | 131072 | 50e0e865 | 201ef385c228c124ed9412002233a501ea514efd | maincpu | 1 | good | - |
| 31.12f | 131072 | eae93bd1 | b320a00b67ea3c7fffc6c37d57863163975f7b80 | maincpu | 40000 | good | - |
| 36.12h | 131072 | b904a31d | 5509d1024151eb8548fd1b29e6c0c95775c61364 | maincpu | 40001 | good | - |
| st-14.8h | 524288 | 9b3cfc08 | a7d7f270a097437affa845d80bed82a1fa874878 | maincpu | 80000 | good | st-14.8h |
| st-2.8a | 524288 | 4eee9aea | 5e619fd5f3f1181e32a8fd9dbb4661d74ff8a484 | gfx | 0 | good | st-2.8a |
| st-11.10a | 524288 | 2d7f21e4 | 593cec513de40ff802084d54313bb25a4561e25d | gfx | 2 | good | st-11.10a |
| st-5.4a | 524288 | 7705aa46 | 6cbfa30b2852fd117d117beefba434ce41d24c2f | gfx | 4 | good | st-5.4a |
| st-9.6a | 524288 | 5b18b722 | cf71c62348ca6b404279e87a6686cb3a842eb381 | gfx | 6 | good | st-9.6a |
| st-1.7a | 524288 | 005f000b | e6f65af7cc3295be9efaaded352e7ae6320b4133 | gfx | 200000 | good | st-1.7a |
| st-10.9a | 524288 | b9441519 | bb0926dc484dae4f64c5e5a6bce20afdc7aeba55 | gfx | 200002 | good | st-10.9a |
| st-4.3a | 524288 | b7d04e8b | 5c5a079baa694927c33d0e0c23e5ff09d6c9d985 | gfx | 200004 | good | st-4.3a |
| st-8.5a | 524288 | 6b4713b4 | 759b8b1fc7a5c4b00d74a27c2dd11667db44b09e | gfx | 200006 | good | st-8.5a |
| 09.12b | 65536 | 08d63519 | c120ecfe25c3c50bc51bc7d5a9ef1c8ca6591240 | audiocpu | 0 | good | - |
| 18.11c | 131072 | 4386bc80 | fb2b261995aeacfa13e7ee40b1a973dfb178f015 | oki | 0 | good | 18.11c |
| 19.12c | 131072 | 444536d7 | a14f5de2f6b5b29ae5161dca1f8c08c566301a91 | oki | 20000 | good | 19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| st24b2.1a | 279 | - | - | bboardplds | 0 | nodump | - |
| lwio.11e | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | lwio.11e |

### strideruc (clon de strider)

Strider (USA, B-Board 90629B-3, buggy Street Fighter II conversion)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 34.8f | 524288 | e0fb5657 | 6c7f668220de80169feea35371aff363f67f7b0c | maincpu | 0 | good | - |
| 33.6f | 524288 | 9b3cfc08 | a7d7f270a097437affa845d80bed82a1fa874878 | maincpu | 80000 | good | st-14.8h |
| 6.8a | 524288 | 4eee9aea | 5e619fd5f3f1181e32a8fd9dbb4661d74ff8a484 | gfx | 0 | good | st-2.8a |
| 8.10a | 524288 | 2d7f21e4 | 593cec513de40ff802084d54313bb25a4561e25d | gfx | 2 | good | st-11.10a |
| 5.7a | 524288 | 7705aa46 | 6cbfa30b2852fd117d117beefba434ce41d24c2f | gfx | 4 | good | st-5.4a |
| 7.9a | 524288 | 5b18b722 | cf71c62348ca6b404279e87a6686cb3a842eb381 | gfx | 6 | good | st-9.6a |
| 15.8c | 524288 | 005f000b | e6f65af7cc3295be9efaaded352e7ae6320b4133 | gfx | 200000 | good | st-1.7a |
| 17.10c | 524288 | b9441519 | bb0926dc484dae4f64c5e5a6bce20afdc7aeba55 | gfx | 200002 | good | st-10.9a |
| 14.7c | 524288 | b7d04e8b | 5c5a079baa694927c33d0e0c23e5ff09d6c9d985 | gfx | 200004 | good | st-4.3a |
| 16.9c | 524288 | 6b4713b4 | 759b8b1fc7a5c4b00d74a27c2dd11667db44b09e | gfx | 200006 | good | st-8.5a |
| 9.12a | 65536 | 08d63519 | c120ecfe25c3c50bc51bc7d5a9ef1c8ca6591240 | audiocpu | 0 | good | - |
| 18.11c | 131072 | 4386bc80 | fb2b261995aeacfa13e7ee40b1a973dfb178f015 | oki | 0 | good | 18.11c |
| 19.12c | 131072 | 444536d7 | a14f5de2f6b5b29ae5161dca1f8c08c566301a91 | oki | 20000 | good | 19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| unknown.1a | 279 | - | - | bboardplds | 0 | nodump | - |
| iob1.11d | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | - |
| c632.ic1 | 279 | 0fbd9270 | d7e737b20c44d41e29ca94be56114b31934dde81 | cboardplds | 0 | good | - |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 10000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 10 MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son 167680 ciclos (262 líneas de 512 píxeles a 8 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM y lo que se lee donde no hay nada; G2, la E/S. El CPS-B contesta 0x0000 en su registro 0x00 en `strider`, `striderj`, `striderua`; contesta 0x0407 en su registro 0x08 en `strideruc` (medido; `juegos/strider/src/strider_juego.c`).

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

- Vector y nivel de la IRQ de vídeo: **nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x0004D2. Se pide al empezar el vblank (línea 240).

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
- Interruptores como los lee el 68000 por omisión (byte alto de 0x80001A, 0x80001C y 0x80001E, medidos en MAME): A 0xFF, B 0x8D y C 0xFF en `strider`, `striderj`, `striderua`; A 0xFF, B 0x8D y C 0xFF en `strideruc`.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `strider`, `striderj`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 07 | Coin A | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 02 2 Coins/1 Credit; 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits; 03 1 Coin/6 Credits | - |
  | DSWA | 38 | Coin B | 00 4 Coins/1 Credit; 08 3 Coins/1 Credit; 10 2 Coins/1 Credit; 38* 1 Coin/1 Credit; 30 1 Coin/2 Credits; 28 1 Coin/3 Credits; 20 1 Coin/4 Credits; 18 1 Coin/6 Credits | - |
  | DSWA | C0 | Cabinet | C0* Upright 1 Player; 80 Upright 2 Players; 00 Cocktail | - |
  | DSWB | 07 | Difficulty | 04 1 (Easiest); 05* 2; 06 3; 07 4 (Normal); 03 5; 02 6; 01 7; 00 8 (Hardest) | - |
  | DSWB | 08 | Unused | 08* Off; 00 On | - |
  | DSWB | 30 | Bonus Life | 30 20K, 40K then every 60K; 20 30K, 50K then every 70K; 10 20K & 60K only; 00* 30K & 60K only | - |
  | DSWB | C0 | Internal Diff. on Life Loss | C0 -3; 00 -1; 80* Default | - |
  | DSWC | 03 | Lives | 00 2; 03* 3; 02 4; 01 5 | - |
  | DSWC | 04 | Freeze | 04* Off; 00 On | - |
  | DSWC | 08 | Free Play | 08* Off; 00 On | - |
  | DSWC | 10 | Flip Screen | 10* Off; 00 On | - |
  | DSWC | 20 | Demo Sounds | 00 Off; 20* On | - |
  | DSWC | 40 | Allow Continue | 00 No; 40* Yes | - |
  | DSWC | 80 | Game Mode | 80* Game; 00 Test | - |
  | IN0 | 40 | Service Mode | 40* Off; 00 On | - |

  `striderua`, `strideruc`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 07 | Coin A | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 02 2 Coins/1 Credit; 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits; 03 1 Coin/6 Credits | - |
  | DSWA | 38 | Coin B | 00 4 Coins/1 Credit; 08 3 Coins/1 Credit; 10 2 Coins/1 Credit; 38* 1 Coin/1 Credit; 30 1 Coin/2 Credits; 28 1 Coin/3 Credits; 20 1 Coin/4 Credits; 18 1 Coin/6 Credits | - |
  | DSWA | C0 | Cabinet | C0* Upright 1 Player; 80 Upright 2 Players; 00 Cocktail | - |
  | DSWB | 07 | Difficulty | 04 1 (Easiest); 05* 2; 06 3; 07 4 (Normal); 03 5; 02 6; 01 7; 00 8 (Hardest) | - |
  | DSWB | 08 | 2 Coins to Start, 1 to Continue | 08* Off; 00 On | - |
  | DSWB | 30 | Bonus Life | 30 20K, 40K then every 60K; 20 30K, 50K then every 70K; 10 20K & 60K only; 00* 30K & 60K only | - |
  | DSWB | C0 | Internal Diff. on Life Loss | C0 -3; 00 -1; 80* Default | - |
  | DSWC | 03 | Lives | 00 2; 03* 3; 02 4; 01 5 | - |
  | DSWC | 04 | Freeze | 04* Off; 00 On | - |
  | DSWC | 08 | Free Play | 08* Off; 00 On | - |
  | DSWC | 10 | Flip Screen | 10* Off; 00 On | - |
  | DSWC | 20 | Demo Sounds | 00 Off; 20* On | - |
  | DSWC | 40 | Allow Continue | 00 No; 40* Yes | - |
  | DSWC | 80 | Game Mode | 80* Game; 00 Test | - |
  | IN0 | 40 | Service Mode | 40* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 8 vías, 3 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al terminar un fotograma y el juego la ve desde el vblank siguiente (`striderrun` hace lo mismo).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el juego la tiene enmascarada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `striderrun`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main ff0000 10000
- video main 900000 30000
- zram audio d000 800
- ram_baja_sin_pila main ff0000 aee
- ram_alta_sin_pila main ff0bee f412

La pila de supervisor nace en 0xFF0BEE y no bajó de 0xFF0B94 en 3000 fotogramas de partida. Se deja fuera 0xFF0AEE-0xFF0BED: lo que guarda
depende de la instrucción exacta en la que llega la IRQ. Las de usuario anduvieron entre 0xFF07DE y 0xFF0B4E.

La RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo
que el Z80 escribe en 0xF000-0xF00F.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`) | MIT | la de su `PROCEDENCIA.md` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios | MIT | la de su `PROCEDENCIA.md` |
| YM2151 OPM | `nucleos/ym2151` (port a C de ymfm, de Aaron Giles) | BSD-3-Clause | la de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | `nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME | BSD-3-Clause (la de MAME) | la de su `PROCEDENCIA.md` |
| Chips de vídeo y de E/S | `placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de este juego (`src/strider_juego.c`) se midieron en MAME, sin leer su código | BSD-3-Clause (la de MAME) y MIT | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM | MIT | este repo |
