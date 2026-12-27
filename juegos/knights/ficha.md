# Ficha: knights

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

knights

## Sets

Padre: knights — Knights of the Round (World 911127) (1991, Capcom).
Driver en MAME: `capcom/cps1.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| knights | - | 1991 | Capcom | 3 | 2 | Knights of the Round (World 911127) |
| knightsj | knights | 1991 | Capcom | 3 | 2 | Knights of the Round (Japan 911127, B-Board 91634B-2) |
| knightsja | knights | 1991 | Capcom | 3 | 2 | Knights of the Round (Japan 911127, B-Board 89625B-1) |
| knightsu | knights | 1991 | Capcom | 3 | 2 | Knights of the Round (USA 911127) |

### knights (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| kr_23e.8f | 524288 | 1b3997eb | 724b68eff319fcdf0dd3bc1eb6662996c1f6ecd9 | maincpu | 0 | good | - |
| kr_22.7f | 524288 | d0b671a9 | 9865472c5fc3f617345e23b5de5a9ba177945b5a | maincpu | 80000 | good | - |
| kr-5m.3a | 524288 | 9e36c1a4 | 772daae74e119371dfb76fde9775bda78a8ba125 | gfx | 0 | good | - |
| kr-7m.5a | 524288 | c5832cae | a188cf401cd3a2909b377d3059f14d22ec3b0643 | gfx | 2 | good | - |
| kr-1m.4a | 524288 | f095be2d | 0427d1574062f277a9d04440019d5638b05de561 | gfx | 4 | good | - |
| kr-3m.6a | 524288 | 179dfd96 | b1844e69da7ab13474da569978d5b47deb8eb2be | gfx | 6 | good | - |
| kr-6m.7a | 524288 | 1f4298d2 | 4b162a7f649b0bcd676f8ca0c5eee9a1250d6452 | gfx | 200000 | good | - |
| kr-8m.9a | 524288 | 37fa8751 | b88b39d1f08621f15a5620095aef998346fa9891 | gfx | 200002 | good | - |
| kr-2m.8a | 524288 | 0200bc3d | c900b1be2b4e49b951e5c1e3fd1e19d21b82986e | gfx | 200004 | good | - |
| kr-4m.10a | 524288 | 0bb2b4e7 | 983b800925d58e4aeb4e5105f93ed5faf66d009c | gfx | 200006 | good | - |
| kr_09.11a | 65536 | 5e44d9ee | 47a7503321be8d52b5c44af838e3bb82ee15a415 | audiocpu | 0 | good | - |
| kr_18.11c | 131072 | da69d15f | 9616207e693bae85705f786cef60b9f6951b5067 | oki | 0 | good | - |
| kr_19.12c | 131072 | bfc654e9 | 01b3d92e4dedf55ea3933d387c7ddb9ba2549773 | oki | 20000 | good | - |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | - |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | - |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | - |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | - |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | - |
| kr63b.1a | 279 | fd5b6522 | 5e6ebb2d736415402920a30d331d4b6dab557e5e | bboardplds | 0 | good | - |
| iob1.12d | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | - |
| bprg1.11d | 279 | 31793da7 | 400fa7ac517421c978c1ee7773c30b9ed0c5d3f3 | bboardplds | 0 | good | - |
| ioc1.ic7 | 260 | a399772d | 55471189db573dd61e3087d12c55564291672c77 | cboardplds | 0 | good | - |
| c632.ic1 | 279 | 0fbd9270 | d7e737b20c44d41e29ca94be56114b31934dde81 | cboardplds | 0 | good | - |

### knightsj (clon de knights)

Knights of the Round (Japan 911127, B-Board 91634B-2)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| kr_23j.8f | 524288 | eae7417f | 2ec808265a9a231922e2397d7e8f3c3841a90859 | maincpu | 0 | good | - |
| kr_22.7f | 524288 | d0b671a9 | 9865472c5fc3f617345e23b5de5a9ba177945b5a | maincpu | 80000 | good | kr_22.7f |
| kr_01.3a | 524288 | 9e36c1a4 | 772daae74e119371dfb76fde9775bda78a8ba125 | gfx | 0 | good | kr-5m.3a |
| kr_02.4a | 524288 | c5832cae | a188cf401cd3a2909b377d3059f14d22ec3b0643 | gfx | 2 | good | kr-7m.5a |
| kr_03.5a | 524288 | f095be2d | 0427d1574062f277a9d04440019d5638b05de561 | gfx | 4 | good | kr-1m.4a |
| kr_04.6a | 524288 | 179dfd96 | b1844e69da7ab13474da569978d5b47deb8eb2be | gfx | 6 | good | kr-3m.6a |
| kr_05.7a | 524288 | 1f4298d2 | 4b162a7f649b0bcd676f8ca0c5eee9a1250d6452 | gfx | 200000 | good | kr-6m.7a |
| kr_06.8a | 524288 | 37fa8751 | b88b39d1f08621f15a5620095aef998346fa9891 | gfx | 200002 | good | kr-8m.9a |
| kr_07.9a | 524288 | 0200bc3d | c900b1be2b4e49b951e5c1e3fd1e19d21b82986e | gfx | 200004 | good | kr-2m.8a |
| kr_08.10a | 524288 | 0bb2b4e7 | 983b800925d58e4aeb4e5105f93ed5faf66d009c | gfx | 200006 | good | kr-4m.10a |
| kr_09.12a | 65536 | 5e44d9ee | 47a7503321be8d52b5c44af838e3bb82ee15a415 | audiocpu | 0 | good | kr_09.11a |
| kr_18.11c | 131072 | da69d15f | 9616207e693bae85705f786cef60b9f6951b5067 | oki | 0 | good | kr_18.11c |
| kr_19.12c | 131072 | bfc654e9 | 01b3d92e4dedf55ea3933d387c7ddb9ba2549773 | oki | 20000 | good | kr_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| kr63b.1a | 279 | fd5b6522 | 5e6ebb2d736415402920a30d331d4b6dab557e5e | bboardplds | 0 | good | kr63b.1a |
| iob1.12d | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.12d |
| bprg1.11d | 279 | 31793da7 | 400fa7ac517421c978c1ee7773c30b9ed0c5d3f3 | bboardplds | 0 | good | bprg1.11d |
| ioc1.ic7 | 260 | a399772d | 55471189db573dd61e3087d12c55564291672c77 | cboardplds | 0 | good | ioc1.ic7 |
| c632.ic1 | 279 | 0fbd9270 | d7e737b20c44d41e29ca94be56114b31934dde81 | cboardplds | 0 | good | c632.ic1 |

### knightsja (clon de knights)

Knights of the Round (Japan 911127, B-Board 89625B-1)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| krj_36.12f | 131072 | ad3d1a8e | 327f9e818f1500836fc549afeffbb2a3c5aafe8c | maincpu | 0 | good | - |
| krj_42.12h | 131072 | e694a491 | 5a4d27c879c10032c49880019501de3e45ab1b35 | maincpu | 1 | good | - |
| krj_37.13f | 131072 | 85596094 | 74ad294de63aa6b60aa8b885c45c3d41a07ce19a | maincpu | 40000 | good | - |
| krj_43.13h | 131072 | 9198bf8f | aa3610600286ab25ce81705ea1319d42e7cc7f6c | maincpu | 40001 | good | - |
| kr_34.10f | 131072 | fe6eb08d | a67ca33895ff7f41e8521ff7b39e629048d04d30 | maincpu | 80000 | good | - |
| kr_40.10h | 131072 | 1172806d | 5ad08bf9bada036d89a55f5a542ee1db22df45b2 | maincpu | 80001 | good | - |
| kr_35.11f | 131072 | f854b020 | 3d8bd0ab5e0fa2da3c868b591edff5c66f1f08ed | maincpu | c0000 | good | - |
| kr_41.11h | 131072 | eb52e78d | b9462c9d97848a6dc4d55475053824df8c9e7f02 | maincpu | c0001 | good | - |
| kr_09.4b | 131072 | 08b76e10 | b18833c4794ef59f8eaf7aef4d62790c3fec9d4d | gfx | 0 | good | - |
| kr_01.4a | 131072 | 40cecf5c | a628199e1808664c403d0de183d1c6ae01670c57 | gfx | 1 | good | - |
| kr_13.9b | 131072 | 435aaa03 | 60af266dccab12220d7efce68887b64826aba37d | gfx | 2 | good | - |
| kr_05.9a | 131072 | 5b8a615b | 42aebdb7f338eac9a29380cb0b7553f0d3eaac04 | gfx | 3 | good | - |
| kr_24.5e | 131072 | de65153e | f28fcde0d08634d036d07c2a699026007d19718f | gfx | 4 | good | - |
| kr_17.5c | 131072 | b171c968 | cdbd7b0dc9fd2f3f027796d8f5cabf0a92a11941 | gfx | 5 | good | - |
| kr_38.8h | 131072 | f4466bf4 | 86e1ffc354b189504ca8f96143a62344a530d267 | gfx | 6 | good | - |
| kr_32.8f | 131072 | 87380ddd | 01e864060adcdafad987c5758db593525faed589 | gfx | 7 | good | - |
| kr_10.5b | 131072 | 37006d66 | 0efec364ed5b0e121023bc3424d51241a4b208e0 | gfx | 100000 | good | - |
| kr_02.5a | 131072 | b54612e3 | 1d33cf99fdaf3bf5c8d212d1a7c71f085c6c2cd4 | gfx | 100001 | good | - |
| kr_14.10b | 131072 | 0ae88766 | 5e3954b51b030d6e7cabd8f94cb849e963cc7d52 | gfx | 100002 | good | - |
| kr_06.10a | 131072 | ecb1a09a | bbd96260774f52e50377ad020fc94d1b120f0a37 | gfx | 100003 | good | - |
| kr_25.7e | 131072 | 9aace189 | 95332a14dbe9d24a7e294a26530913b8cb5237f2 | gfx | 100004 | good | - |
| kr_18.7c | 131072 | 09fa14a5 | 36e7412a317d5f8b528d914d7e6c3c1872eb8533 | gfx | 100005 | good | - |
| kr_39.9h | 131072 | fd8a9aeb | a38ea74de95a78fc72c6ad165157e4c22aaa5aed | gfx | 100006 | good | - |
| kr_33.9f | 131072 | 11803e95 | 71603ba4a85967dd434d8499738014a9227d1d26 | gfx | 100007 | good | - |
| kr_11.7b | 131072 | a967ceb3 | 43cdc0e0114f7ccedc7db5cd49b9041ed1a2614f | gfx | 200000 | good | - |
| kr_03.7a | 131072 | ea10db07 | e537f3983ac32abcef06fa45afe51f82c87bfa86 | gfx | 200001 | good | - |
| kr_15.11b | 131072 | 8140b83b | e9cec517d84aa688d60f4201bcee00dbcdd44798 | gfx | 200002 | good | - |
| kr_07.11a | 131072 | 6af10648 | b1d6c908496b1197e23571f5230f017502d5018c | gfx | 200003 | good | - |
| kr_26.8e | 131072 | 8865d86b | a79b528d2f94ee350a39eb59860189809267cfad | gfx | 200004 | good | - |
| kr_19.8c | 131072 | 029f4abe | e0f02d18e2a51eb02cabe507fbe77031ee3e67e7 | gfx | 200005 | good | - |
| kr_28.10e | 131072 | 5f84f92f | 77b254e8159024490497533073fe302a82531835 | gfx | 200006 | good | - |
| kr_21.10c | 131072 | 01b35065 | 8a98860ec453ac88a3c0fc19c117bd4131d0c97c | gfx | 200007 | good | - |
| kr_12.8b | 131072 | 03d945b1 | 88588891422247e6ab42f35a1b91a5801b8fd5b0 | gfx | 300000 | good | - |
| kr_04.8a | 131072 | e30c8388 | aa519f298f4156b339eb81767ca585e62dc9f4b5 | gfx | 300001 | good | - |
| kr_16.12b | 131072 | 40c39d1b | 578d081f5e1bbfdc30b286cdd5165474b3ed79f7 | gfx | 300002 | good | - |
| kr_08.12a | 131072 | d310c9e8 | e23a4b318e7d3d6ea3bc6dd4509f49cd656d3d63 | gfx | 300003 | good | - |
| kr_27.9e | 131072 | 3e041444 | 7f84158bf2466625ff50befed7e3008b8fe09f70 | gfx | 300004 | good | - |
| kr_20.9c | 131072 | bd4bffb8 | b8f1162427a46ca9d2833390edc5723d28817a08 | gfx | 300005 | good | - |
| kr_29.11e | 131072 | 1387a076 | 5fe32ee8e8557c5bc6c865b2054f3c6c2a1eae7d | gfx | 300006 | good | - |
| kr_22.11c | 131072 | fd351922 | 7e08a9b23bf524d5fd566d81745aee1cd3a0f026 | gfx | 300007 | good | - |
| kr_23.13b | 65536 | 5e44d9ee | 47a7503321be8d52b5c44af838e3bb82ee15a415 | audiocpu | 0 | good | kr_09.11a |
| kr_30.12c | 131072 | da69d15f | 9616207e693bae85705f786cef60b9f6951b5067 | oki | 0 | good | kr_18.11c |
| kr_31.13c | 131072 | bfc654e9 | 01b3d92e4dedf55ea3933d387c7ddb9ba2549773 | oki | 20000 | good | kr_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| kr22b.1a | 279 | f15b2c0f | 07113a14a60b5ba232451bc73e36f7e6a7fee572 | bboardplds | 0 | good | - |
| lwio.12e | 279 | ad52b90c | f0fd6aeea515ee449320fe15684e6b3ab7f97bf4 | bboardplds | 0 | good | - |
| ioc1.ic7 | 260 | a399772d | 55471189db573dd61e3087d12c55564291672c77 | cboardplds | 0 | good | ioc1.ic7 |
| c632.ic1 | 279 | 0fbd9270 | d7e737b20c44d41e29ca94be56114b31934dde81 | cboardplds | 0 | good | c632.ic1 |

### knightsu (clon de knights)

Knights of the Round (USA 911127)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| kr_23u.8f | 524288 | 252bc2ba | 4f4901c253bd64bbe68ea01994ae663fe2ccd056 | maincpu | 0 | good | - |
| kr_22.7f | 524288 | d0b671a9 | 9865472c5fc3f617345e23b5de5a9ba177945b5a | maincpu | 80000 | good | kr_22.7f |
| kr-5m.3a | 524288 | 9e36c1a4 | 772daae74e119371dfb76fde9775bda78a8ba125 | gfx | 0 | good | kr-5m.3a |
| kr-7m.5a | 524288 | c5832cae | a188cf401cd3a2909b377d3059f14d22ec3b0643 | gfx | 2 | good | kr-7m.5a |
| kr-1m.4a | 524288 | f095be2d | 0427d1574062f277a9d04440019d5638b05de561 | gfx | 4 | good | kr-1m.4a |
| kr-3m.6a | 524288 | 179dfd96 | b1844e69da7ab13474da569978d5b47deb8eb2be | gfx | 6 | good | kr-3m.6a |
| kr-6m.7a | 524288 | 1f4298d2 | 4b162a7f649b0bcd676f8ca0c5eee9a1250d6452 | gfx | 200000 | good | kr-6m.7a |
| kr-8m.9a | 524288 | 37fa8751 | b88b39d1f08621f15a5620095aef998346fa9891 | gfx | 200002 | good | kr-8m.9a |
| kr-2m.8a | 524288 | 0200bc3d | c900b1be2b4e49b951e5c1e3fd1e19d21b82986e | gfx | 200004 | good | kr-2m.8a |
| kr-4m.10a | 524288 | 0bb2b4e7 | 983b800925d58e4aeb4e5105f93ed5faf66d009c | gfx | 200006 | good | kr-4m.10a |
| kr_09.11a | 65536 | 5e44d9ee | 47a7503321be8d52b5c44af838e3bb82ee15a415 | audiocpu | 0 | good | kr_09.11a |
| kr_18.11c | 131072 | da69d15f | 9616207e693bae85705f786cef60b9f6951b5067 | oki | 0 | good | kr_18.11c |
| kr_19.12c | 131072 | bfc654e9 | 01b3d92e4dedf55ea3933d387c7ddb9ba2549773 | oki | 20000 | good | kr_19.12c |
| buf1 | 279 | eb122de7 | b26b5bfe258e3e184f069719f9fd008d6b8f6b9b | aboardplds | 0 | good | buf1 |
| ioa1 | 279 | 59c7ee3b | fbb887c5b4f5cb8df77cec710eaac2985bc482a6 | aboardplds | 0 | good | ioa1 |
| prg1 | 279 | f1129744 | a5300f301c1a08a7da768f0773fa0fe3f683b237 | aboardplds | 0 | good | prg1 |
| rom1 | 279 | 41dc73b9 | 7d4c9f1693c821fbf84e32dd6ef62ddf14967845 | aboardplds | 0 | good | rom1 |
| sou1 | 279 | 84f4b2fe | dcc9e86cc36316fe42eace02d6df75d08bc8bb6d | aboardplds | 0 | good | sou1 |
| kr63b.1a | 279 | fd5b6522 | 5e6ebb2d736415402920a30d331d4b6dab557e5e | bboardplds | 0 | good | kr63b.1a |
| iob1.12d | 279 | 3abc0700 | 973043aa46ec6d5d1db20dc9d5937005a0f9f6ae | bboardplds | 0 | good | iob1.12d |
| bprg1.11d | 279 | 31793da7 | 400fa7ac517421c978c1ee7773c30b9ed0c5d3f3 | bboardplds | 0 | good | bprg1.11d |
| ioc1.ic7 | 260 | a399772d | 55471189db573dd61e3087d12c55564291672c77 | cboardplds | 0 | good | ioc1.ic7 |
| c632.ic1 | 279 | 0fbd9270 | d7e737b20c44d41e29ca94be56114b31934dde81 | cboardplds | 0 | good | c632.ic1 |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 10000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 10 MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son 167680 ciclos (262 líneas de 512 píxeles a 8 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM y lo que se lee donde no hay nada; G2, la E/S. El CPS-B no contesta ninguna identificación en `knights`, `knightsj`, `knightsu`; no contesta ninguna identificación en `knightsja` (medido; `juegos/knights/src/knights_juego.c`).

  | Direcciones | Qué es |
  |---|---|
  | 0x000000-0x3FFFFF | ROM; lo que no tiene chip se lee como 0 |
  | 0x800000-0x800007 | Entradas de P1 y P2 (joystick y botones 1-3) |
  | 0x800018-0x80001F | Monedas, servicio y Start; interruptores DIP A, B y C |
  | 0x800030-0x800037 | Contadores y bloqueo de monedas |
  | 0x800100-0x80013F | CPS-A (solo escritura) |
  | 0x800140-0x80017F | CPS-B: identificación, multiplicador, botones 4-6 y prioridades; cambia según la placa |
  | 0x800174 | Bloqueo de monedas de P3 |
  | 0x800176 | Entradas de P3: joystick, botones 1 y 2, moneda y Start |
  | 0x800180-0x80018F | Latches de sonido 1 y 2 |
  | 0x900000-0x92FFFF | RAM de vídeo, 192 KiB |
  | 0xFF0000-0xFFFFFF | RAM de trabajo, 64 KiB |

- Vector y nivel de la IRQ de vídeo: **nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x000B24. Se pide al empezar el vblank (línea 240).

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
- Interruptores como los lee el 68000 por omisión (byte alto de 0x80001A, 0x80001C y 0x80001E, medidos en MAME): A 0xFF, B 0xFC y C 0x9F en `knights`, `knightsj`, `knightsu`; A 0xFF, B 0xFC y C 0x9F en `knightsja`.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `knights`, `knightsj`, `knightsja`, `knightsu`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSWA | 07 | Coinage | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 02 2 Coins/1 Credit; 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits; 03 1 Coin/6 Credits | - |
  | DSWA | 08 | Unused | 08* Off; 00 On | - |
  | DSWA | 10 | Unused | 10* Off; 00 On | - |
  | DSWA | 20 | Unused | 20* Off; 00 On | - |
  | DSWA | 40 | 2 Coins to Start, 1 to Continue | 40* Off; 00 On | - |
  | DSWA | 80 | Unused | 80* Off; 00 On | - |
  | DSWB | 07 | Enemy's attack frequency | 07 1 (Easiest); 06 2; 05 3; 04* 4 (Normal); 03 5; 02 6; 01 7; 00 8 (Hardest) | - |
  | DSWB | 38 | Enemy's attack power | 00 1 (Easiest); 08 2; 10 3; 38* 4 (Normal); 30 5; 28 6; 20 7; 18 8 (Hardest) | - |
  | DSWB | 40 | Coin Slots | 00 1; 40* 3 | - |
  | DSWB | 80 | Play Mode | 00 2 Players; 80* 3 Players | - |
  | DSWC | 03 | Lives | 00 1; 03* 2; 02 3; 01 4 | - |
  | DSWC | 04 | Free Play | 04* Off; 00 On | - |
  | DSWC | 08 | Freeze | 08* Off; 00 On | - |
  | DSWC | 10 | Flip Screen | 10* Off; 00 On | - |
  | DSWC | 20 | Demo Sounds | 20 Off; 00* On | - |
  | DSWC | 40 | Allow Continue | 40 No; 00* Yes | - |
  | DSWC | 80 | Game Mode | 80* Game; 00 Test | - |

## Entradas

- Jugadores: 3; monedas: 3; servicio: sí.
- Control `joy`, 8 vías, 2 botones: jugadores 1, 2, 3.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al terminar un fotograma y el juego la ve desde el vblank siguiente (`knightsrun` hace lo mismo).

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el juego la tiene enmascarada no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `knightsrun`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main ff0000 10000
- video main 900000 30000
- zram audio d000 800
- ram_baja_sin_pila main ff0000 80d6
- ram_alta_sin_pila main ff81d6 7e2a

La pila de supervisor nace en 0xFF81D6 y no bajó de 0xFF817C en 3000 fotogramas de partida. Se deja fuera 0xFF80D6-0xFF81D5: lo que guarda
depende de la instrucción exacta en la que llega la IRQ. Las de usuario anduvieron entre 0xFF8236 y 0xFF89D6.

La RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo
que el Z80 escribe en 0xF000-0xF00F.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`) | MIT | la de su `PROCEDENCIA.md` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios | MIT | la de su `PROCEDENCIA.md` |
| YM2151 OPM | `nucleos/ym2151` (port a C de ymfm, de Aaron Giles) | BSD-3-Clause | la de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | `nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME | BSD-3-Clause (la de MAME) | la de su `PROCEDENCIA.md` |
| Chips de vídeo y de E/S | `placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de este juego (`src/knights_juego.c`) se midieron en MAME, sin leer su código | BSD-3-Clause (la de MAME) y MIT | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM | MIT | este repo |
