# Ficha: cawing

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

cawing

## Sets

Padre: cawing — Carrier Air Wing (World 901012) (1990, Capcom).
Driver en MAME: `capcom/cps1.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| cawing | - | 1990 | Capcom | 2 | 3 | Carrier Air Wing (World 901012) |
| cawingj | cawing | 1990 | Capcom | 2 | 3 | U.S. Navy (Japan 901012) |
| cawingr1 | cawing | 1990 | Capcom | 2 | 3 | Carrier Air Wing (World 901009) |
| cawingu | cawing | 1990 | Capcom | 2 | 3 | Carrier Air Wing (USA 901130) |
| cawingur1 | cawing | 1990 | Capcom | 2 | 3 | Carrier Air Wing (USA 901012) |

### cawing (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| cae_30a.11f | 131072 | 91fceacd | 4845999a96fee829264346ca399fdd64a8408001 | maincpu | 0 | good | - |
| cae_35a.11h | 131072 | 3ef03083 | 297dfc9ec1e0f07d6083bf5efaa0de8d0fb361fa | maincpu | 1 | good | - |
| cae_31a.12f | 131072 | e5b75caf | 4d04220c78620867b7598deea5685bbe88298ae6 | maincpu | 40000 | good | - |
| cae_36a.12h | 131072 | c73fd713 | fa202c252b2cc5972d42d634c466d89cf8b5d178 | maincpu | 40001 | good | - |
| ca-32m.8h | 524288 | 0c4837d4 | 1c61958b43066b59d86eb4bae0b52c3109be4b07 | maincpu | 80000 | good | - |
| ca-5m.7a | 524288 | 66d4cc37 | d355ea64ff29d228dcbfeee72bcf11882bf1cd9d | gfx | 0 | good | - |
| ca-7m.9a | 524288 | b6f896f2 | bdb6820b81fbce77d7eacb01777af7c380490402 | gfx | 2 | good | - |
| ca-1m.3a | 524288 | 4d0620fd | 5f62cd551b6a230edefd81fa60c10c84186ca804 | gfx | 4 | good | - |
| ca-3m.5a | 524288 | 0b0341c3 | c31f0e78f49d94ea9dea20eb0cbd98a6c613bcbf | gfx | 6 | good | - |
| ca_9.12b | 65536 | 96fe7485 | 10466889dfc6bc8afd3075385e241a16372efbeb | audiocpu | 0 | good | - |
| ca_18.11c | 131072 | 4a613a2c | 06e10644fc60925b85d2ca0888c9fa057bfe996a | oki | 0 | good | - |
| ca_19.12c | 131072 | 74584493 | 5cfb15f1b9729323707972646313aee8ab3ac4eb | oki | 20000 | good | - |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | - |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | - |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | - |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | - |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | - |
| ca24b.1a | 279 | 76ec0b1c | 71a7e22613981182fd5b1156f4e495337ab8a172 | bboardplds | 0 | good | - |
| iob1.11e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | - |

### cawingj (clon de cawing)

U.S. Navy (Japan 901012)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| caj_36a.12f | 131072 | 91fceacd | 4845999a96fee829264346ca399fdd64a8408001 | maincpu | 0 | good | cae_30a.11f |
| caj_42a.12h | 131072 | 039f8362 | 3fc7a642ddeaf94abdfdd5788a4b3c3b1f1b4c5e | maincpu | 1 | good | - |
| caj_37a.13f | 131072 | e5b75caf | 4d04220c78620867b7598deea5685bbe88298ae6 | maincpu | 40000 | good | cae_31a.12f |
| caj_43a.13h | 131072 | c73fd713 | fa202c252b2cc5972d42d634c466d89cf8b5d178 | maincpu | 40001 | good | cae_36a.12h |
| caj_34.10f | 131072 | 51ea57f4 | 7d7080dbf4b6f9b801b796937e9c3c45afed602f | maincpu | 80000 | good | - |
| caj_40.10h | 131072 | 2ab71ae1 | 23814b58322902b23c4bdd744e60d819811462cc | maincpu | 80001 | good | - |
| caj_35.11f | 131072 | 01d71973 | 1f5fc0d47f1456a6338284f883dabc89697f8aa5 | maincpu | c0000 | good | - |
| caj_41.11h | 131072 | 3a43b538 | 474a701500632cbd395ae404ede1d10a9969b342 | maincpu | c0001 | good | - |
| caj_09.4b | 131072 | 41b0f9a6 | 5a59df64d0c665d5d479ef2d9e7ec191ca0e7a92 | gfx | 0 | good | - |
| caj_01.4a | 131072 | 1002d0b8 | 896bec683c1164c6f1fa1d81cadb8a1c549d4a4e | gfx | 1 | good | - |
| caj_13.9b | 131072 | 6f3948b2 | 942d37b84c727074941316b042679110594ae249 | gfx | 2 | good | - |
| caj_05.9a | 131072 | 207373d7 | 4fa67c847f65e2657900f4fc93f1d8a7b95c12e6 | gfx | 3 | good | - |
| caj_24.5e | 131072 | e356aad7 | 55f1489044e70a57ad15e1f2c20567bd6c770f71 | gfx | 4 | good | - |
| caj_17.5c | 131072 | 540f2fd8 | 4f500c7795aa41d472c59d2594fc84f6b17ed137 | gfx | 5 | good | - |
| caj_38.8h | 131072 | 2464d4ab | 092864551e7c1c6adbeb901a556f650ccf6ca2f4 | gfx | 6 | good | - |
| caj_32.8f | 131072 | 9b5836b3 | 3fda5409d99104f355fa42ec413ccb799d1506c9 | gfx | 7 | good | - |
| caj_10.5b | 131072 | bf8a5f52 | 8cdd31a58de560d282e708c57cda0fefa7d6c92f | gfx | 100000 | good | - |
| caj_02.5a | 131072 | 125b018d | edb3271f668e0328efd59e0929ee86efd5aa7b1f | gfx | 100001 | good | - |
| caj_14.10b | 131072 | 8458e7d7 | 7ebe0a3597a7d8482c2d33640ed1b994fd3a02b2 | gfx | 100002 | good | - |
| caj_06.10a | 131072 | cf80e164 | d83573947fec01a9814919df719474aa3e6ae9a0 | gfx | 100003 | good | - |
| caj_25.7e | 131072 | cdd0204d | 7cbc129bc148718f8c36e27f05583cdecc57b63e | gfx | 100004 | good | - |
| caj_18.7c | 131072 | 29c1d4b1 | d0109ab2f521786a64548910947ca24976ec1218 | gfx | 100005 | good | - |
| caj_39.9h | 131072 | eea23b67 | 79d35c15b4b4430d90cd6c270cdd3a064bc2e1a3 | gfx | 100006 | good | - |
| caj_33.9f | 131072 | dde3891f | 25b8069a9c8615323b94157b1ce39805559b68f4 | gfx | 100007 | good | - |
| caj_23.13b | 65536 | 96fe7485 | 10466889dfc6bc8afd3075385e241a16372efbeb | audiocpu | 0 | good | ca_9.12b |
| caj_30.12c | 131072 | 4a613a2c | 06e10644fc60925b85d2ca0888c9fa057bfe996a | oki | 0 | good | ca_18.11c |
| caj_31.13c | 131072 | 74584493 | 5cfb15f1b9729323707972646313aee8ab3ac4eb | oki | 20000 | good | ca_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| ca22b.1a | 279 | 5152e678 | ac61df30cd073b26f2145e3ea0c513ec804d047a | bboardplds | 0 | good | - |
| iob1.12e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.11e |

### cawingr1 (clon de cawing)

Carrier Air Wing (World 901009)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| cae_30.11f | 131072 | 23305cd5 | 59cbcb79c171b433f278e128c73cdd3635876370 | maincpu | 0 | good | - |
| cae_35.11h | 131072 | 69419113 | cfbb6dbbe224ffaf7747fd70b65a7dbd4f696fe9 | maincpu | 1 | good | - |
| cae_31.12f | 131072 | 9008dfb3 | 81fdd21606caabe9e0df773fc33377c958ab80f6 | maincpu | 40000 | good | - |
| cae_36.12h | 131072 | 4dbf6f8e | a2da49dce72c2366381bd8bea8ce4eba0b70d78c | maincpu | 40001 | good | - |
| ca-32m.8h | 524288 | 0c4837d4 | 1c61958b43066b59d86eb4bae0b52c3109be4b07 | maincpu | 80000 | good | ca-32m.8h |
| ca-5m.7a | 524288 | 66d4cc37 | d355ea64ff29d228dcbfeee72bcf11882bf1cd9d | gfx | 0 | good | ca-5m.7a |
| ca-7m.9a | 524288 | b6f896f2 | bdb6820b81fbce77d7eacb01777af7c380490402 | gfx | 2 | good | ca-7m.9a |
| ca-1m.3a | 524288 | 4d0620fd | 5f62cd551b6a230edefd81fa60c10c84186ca804 | gfx | 4 | good | ca-1m.3a |
| ca-3m.5a | 524288 | 0b0341c3 | c31f0e78f49d94ea9dea20eb0cbd98a6c613bcbf | gfx | 6 | good | ca-3m.5a |
| cae_09.12b | 65536 | 96fe7485 | 10466889dfc6bc8afd3075385e241a16372efbeb | audiocpu | 0 | good | ca_9.12b |
| cae_18.11c | 131072 | 4a613a2c | 06e10644fc60925b85d2ca0888c9fa057bfe996a | oki | 0 | good | ca_18.11c |
| cae_19.12c | 131072 | 74584493 | 5cfb15f1b9729323707972646313aee8ab3ac4eb | oki | 20000 | good | ca_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| ca24b.1a | 279 | 76ec0b1c | 71a7e22613981182fd5b1156f4e495337ab8a172 | bboardplds | 0 | good | ca24b.1a |
| iob1.11e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.11e |

### cawingu (clon de cawing)

Carrier Air Wing (USA 901130)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| cau_36.12f | 131072 | c2574c0c | dc74a02cc81f7ef283e4c750b1f3c08a85c7f9a4 | maincpu | 0 | good | - |
| cau_42.12h | 131072 | d89e00be | 4c64648f0f80c7e85170a50f5e558a100b937c8f | maincpu | 1 | good | - |
| cau_37.13f | 131072 | 8e6d4f8a | dd9c429e753b8e4c10a16f5121ebd727c7c653a4 | maincpu | 40000 | good | - |
| cau_43.13h | 131072 | ece07955 | 46e3f0123c9f651b3d7c3798938ca14dd0227f76 | maincpu | 40001 | good | - |
| cau_34.10f | 131072 | 5fda906e | 7b3ef17d494a2f92e58ab7e34a3beaad8c149fca | maincpu | 80000 | good | - |
| cau_40.10h | 131072 | 736c1835 | a91f479fab30603a111304adc0478d430faa80fc | maincpu | 80001 | good | - |
| cau_35.11f | 131072 | 74c2ddf0 | df1b50649fdad9cc57dfddbf12345056a2f1d121 | maincpu | c0000 | good | - |
| cau_41.11h | 131072 | 2a44bfe5 | f29cf5548e753c79b081e742cf30af9c177c2cc7 | maincpu | c0001 | good | - |
| cau_09.4b | 131072 | d4b17c3a | e5be3afbe0071e3a7c424bae0e9d9445aedd4f4b | gfx | 0 | good | - |
| cau_01.4a | 131072 | 34c3094e | 281b52b1d0b6ff5af47d28f405d09803d8db54f8 | gfx | 1 | good | - |
| cau_13.9b | 131072 | 9d5c7911 | de67245cb097c60c3a5ea0fc6d0a427fc0167338 | gfx | 2 | good | - |
| cau_05.9a | 131072 | f042cc7b | 904b9df5170e86ebc64d61812ff9affdb4722993 | gfx | 3 | good | - |
| cau_24.5e | 131072 | 0eac450f | 0ff0bd0835c91003d0a3ebd6b2b36928a835462e | gfx | 4 | good | - |
| cau_17.5c | 131072 | 4fab0d0c | f05cde37e9860008a777b0def7477203444a84dd | gfx | 5 | good | - |
| cau_38.8h | 131072 | cb96ed24 | 9888181030b0cdd3be34fbae1a178f362187988a | gfx | 6 | good | - |
| cau_32.8f | 131072 | 433a0859 | 76534bf08d0779bd018c2400ac3f1b4b2de27e1c | gfx | 7 | good | - |
| cau_10.5b | 131072 | 4af10ef2 | a118f0ab73b1580ac1e860b615417d2ad423571c | gfx | 100000 | good | - |
| cau_02.5a | 131072 | 3e1f5b34 | baf2a29fd56c24314dca2d1ea0b6eb9e7db1445e | gfx | 100001 | good | - |
| cau_14.10b | 131072 | 2bef78c4 | a72e6ac95b533b19df22272e98af5fa859f6b810 | gfx | 100002 | good | - |
| cau_06.10a | 131072 | 3777ede1 | 46344a5696492351f0ee81b94e9e324f882222ca | gfx | 100003 | good | - |
| cau_25.7e | 131072 | 859ee531 | 59174d333f8a97119e0e733743c06b1fad4d9214 | gfx | 100004 | good | - |
| cau_18.7c | 131072 | 4c52edf1 | acc8e79881d97e0404316c58609577fab4dcb0bb | gfx | 100005 | good | - |
| cau_39.9h | 131072 | 147be975 | 69dbe31ea3bb0ef310a4e02e43aa863e072cd762 | gfx | 100006 | good | - |
| cau_33.9f | 131072 | 8560c130 | dc4d3f7699f208fbf2284efa37fe8634d6881a97 | gfx | 100007 | good | - |
| cau_23.13b | 65536 | 96fe7485 | 10466889dfc6bc8afd3075385e241a16372efbeb | audiocpu | 0 | good | ca_9.12b |
| cau_30.12c | 131072 | 4a613a2c | 06e10644fc60925b85d2ca0888c9fa057bfe996a | oki | 0 | good | ca_18.11c |
| cau_31.13c | 131072 | 74584493 | 5cfb15f1b9729323707972646313aee8ab3ac4eb | oki | 20000 | good | ca_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| ca22b.1a | 279 | 5152e678 | ac61df30cd073b26f2145e3ea0c513ec804d047a | bboardplds | 0 | good | - |
| iob1.12e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.11e |

### cawingur1 (clon de cawing)

Carrier Air Wing (USA 901012)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| cau_30a.11f | 131072 | 91fceacd | 4845999a96fee829264346ca399fdd64a8408001 | maincpu | 0 | good | cae_30a.11f |
| cau_35a.11h | 131072 | f090d9b2 | 261dc4ac79507299a7f9a1ad5edb8425345db06c | maincpu | 1 | good | - |
| cau_31a.12f | 131072 | e5b75caf | 4d04220c78620867b7598deea5685bbe88298ae6 | maincpu | 40000 | good | cae_31a.12f |
| cau_36a.12h | 131072 | c73fd713 | fa202c252b2cc5972d42d634c466d89cf8b5d178 | maincpu | 40001 | good | cae_36a.12h |
| ca-32m.8h | 524288 | 0c4837d4 | 1c61958b43066b59d86eb4bae0b52c3109be4b07 | maincpu | 80000 | good | ca-32m.8h |
| ca-5m.7a | 524288 | 66d4cc37 | d355ea64ff29d228dcbfeee72bcf11882bf1cd9d | gfx | 0 | good | ca-5m.7a |
| ca-7m.9a | 524288 | b6f896f2 | bdb6820b81fbce77d7eacb01777af7c380490402 | gfx | 2 | good | ca-7m.9a |
| ca-1m.3a | 524288 | 4d0620fd | 5f62cd551b6a230edefd81fa60c10c84186ca804 | gfx | 4 | good | ca-1m.3a |
| ca-3m.5a | 524288 | 0b0341c3 | c31f0e78f49d94ea9dea20eb0cbd98a6c613bcbf | gfx | 6 | good | ca-3m.5a |
| cau_09.12b | 65536 | 96fe7485 | 10466889dfc6bc8afd3075385e241a16372efbeb | audiocpu | 0 | good | ca_9.12b |
| cau_18.11c | 131072 | 4a613a2c | 06e10644fc60925b85d2ca0888c9fa057bfe996a | oki | 0 | good | ca_18.11c |
| cau_19.12c | 131072 | 74584493 | 5cfb15f1b9729323707972646313aee8ab3ac4eb | oki | 20000 | good | ca_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| ca24b.1a | 279 | 76ec0b1c | 71a7e22613981182fd5b1156f4e495337ab8a172 | bboardplds | 0 | good | ca24b.1a |
| iob1.11e | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.11e |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 10000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 10 MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son 167680 ciclos (262 líneas de 512 píxeles a 8 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM y lo que se lee donde no hay nada; G2, la E/S. El CPS-B contesta 0x0406 en su registro 0x00 en `cawing`, `cawingj`, `cawingr1`, `cawingur1`; contesta 0x0005 en su registro 0x20 en `cawingu` (medido; `juegos/cawing/src/cawing_juego.c`).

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

- Vector y nivel de la IRQ de vídeo: **nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x000AD4. Se pide al empezar el vblank (línea 240).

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
- Interruptores como los lee el 68000 por omisión (byte alto de 0x80001A, 0x80001C y 0x80001E, medidos en MAME): A 0xFF, B 0xFC y C 0x9F en `cawing`, `cawingj`, `cawingr1`, `cawingur1`; A 0xFF, B 0xFC y C 0x9F en `cawingu`.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `cawing`, `cawingj`, `cawingr1`, `cawingu`, `cawingur1`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 07 | Coin A | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 02 2 Coins/1 Credit; 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits; 03 1 Coin/6 Credits | - |
  | DSWA | 38 | Coin B | 00 4 Coins/1 Credit; 08 3 Coins/1 Credit; 10 2 Coins/1 Credit; 38* 1 Coin/1 Credit; 30 1 Coin/2 Credits; 28 1 Coin/3 Credits; 20 1 Coin/4 Credits; 18 1 Coin/6 Credits | - |
  | DSWA | 40 | 2 Coins to Start, 1 to Continue | 40* Off; 00 On | - |
  | DSWA | 80 | Unused | 80* Off; 00 On | - |
  | DSWB | 07 | Difficulty Level (Enemy's Strength) | 07 1 (Easiest); 06 2; 05 3; 04* 4 (Normal); 03 5; 02 6; 01 7; 00 8 (Hardest) | - |
  | DSWB | 18 | Difficulty Level (Player's Strength) | 10 Easy; 18* Normal; 08 Hard; 00 Hardest | - |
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
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al terminar un fotograma y el juego la ve desde el vblank siguiente (`cawingrun` hace lo mismo).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el juego la tiene enmascarada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `cawingrun`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main ff0000 10000
- video main 900000 30000
- zram audio d000 800
- ram_baja_sin_pila main ff0000 ff00

La pila de supervisor nace en 0x1000000 y no bajó de 0xFFFFA2 en 3000 fotogramas de partida. Se deja fuera 0xFFFF00-0xFFFFFF: lo que guarda
depende de la instrucción exacta en la que llega la IRQ. Las de usuario anduvieron entre 0xFF024C y 0xFF0810.

La RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo
que el Z80 escribe en 0xF000-0xF00F.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`) | MIT | la de su `PROCEDENCIA.md` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios | MIT | la de su `PROCEDENCIA.md` |
| YM2151 OPM | `nucleos/ym2151` (port a C de ymfm, de Aaron Giles) | BSD-3-Clause | la de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | `nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME | BSD-3-Clause (la de MAME) | la de su `PROCEDENCIA.md` |
| Chips de vídeo y de E/S | `placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de este juego (`src/cawing_juego.c`) se midieron en MAME, sin leer su código | BSD-3-Clause (la de MAME) y MIT | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM | MIT | este repo |
