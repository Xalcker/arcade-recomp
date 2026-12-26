# Ficha: ssriders

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

ssriders

## Sets

Padre: ssriders — Sunset Riders (4 Players ver EAC) (1991, Konami).
Driver en MAME: `konami/tmnt2.cpp` (estado `imperfect`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| ssriders | - | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver EAC) |
| ssridersabd | ssriders | 1991 | Konami | 2 | 2 | Sunset Riders (2 Players ver ABD) |
| ssridersadd | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver ADD) |
| ssriderseaa | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver EAA) |
| ssridersebc | ssriders | 1991 | Konami | 2 | 2 | Sunset Riders (2 Players ver EBC) |
| ssridersebd | ssriders | 1991 | Konami | 2 | 2 | Sunset Riders (2 Players ver EBD) |
| ssridersjac | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver JAC) |
| ssridersjad | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver JAD) |
| ssridersjbd | ssriders | 1991 | Konami | 2 | 2 | Sunset Riders (2 Players ver JBD) |
| ssridersuab | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver UAB) |
| ssridersuac | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver UAC) |
| ssridersubc | ssriders | 1991 | Konami | 2 | 2 | Sunset Riders (2 Players ver UBC) |
| ssridersuda | ssriders | 1991 | Konami | 4 | 2 | Sunset Riders (4 Players ver UDA) |

### ssriders (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064eac02.8e | 262144 | 5a5425f4 | 213226558d772f3ae573ee851b881536ce2faa2a | maincpu | 0 | good | - |
| 064eac03.8g | 262144 | 093c00fb | 208a3688504bad3bc23135ceb0f15226dd98558e | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | - |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | - |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | - |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | - |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | - |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | - |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | - |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | - |
| ssriders_eac.nv | 128 | f6d641a7 | 6c680d49e1b07a47b29ff263a6009d226bd120cf | eeprom | 0 | good | - |

### ssridersabd (clon de ssriders)

Sunset Riders (2 Players ver ABD)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064abd02.8e | 262144 | 713406cb | 23769413bfce6cf7039437d0fa25a7b4b9c86387 | maincpu | 0 | good | - |
| 064abd03.8g | 262144 | 680feb3c | 379082cccdbc579a88afcf771f6deb64e4baf4d6 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_abd.nv | 128 | bfdafedf | bc786d4fb3495a6baf2ae13c19392c6740a2be6d | eeprom | 0 | good | - |

### ssridersadd (clon de ssriders)

Sunset Riders (4 Players ver ADD)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064add02.8e | 262144 | 06b0138e | 6d8e00a62faae1b87fafed288a920edd5456b660 | maincpu | 0 | good | - |
| 064add03.8g | 262144 | 03eb8b91 | e12f5e5eb89e59277d027f9942fdc38f67cb1066 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_add.nv | 128 | f06242d5 | 181732b07c74c3f5cfa7838ec029ed42d5216b17 | eeprom | 0 | good | - |

### ssriderseaa (clon de ssriders)

Sunset Riders (4 Players ver EAA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064eaa02.8e | 262144 | 4844660f | d2ef7a1b20f09cb63564e62dfe09bfed098a0faa | maincpu | 0 | good | - |
| 064eaa03.8g | 262144 | 0b9bcc7c | d291da7f1eaa79ab1dfa402b862ba69061c83bdb | maincpu | 1 | good | - |
| 064eaa04.10e | 131072 | 5d917c1c | 3a8b410b27bf5e37f9263945abf85ac69f217350 | maincpu | 80000 | good | - |
| 064eaa05.10g | 131072 | f4647b74 | 653ecbf1f3fc8d304e1c7683b2a1a20bed0aefe0 | maincpu | 80001 | good | - |
| 064eaa01.2f | 65536 | bce45d82 | 7f6d17fad0b556243c59d25a94925d259d98d81a | audiocpu | 0 | good | - |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_eaa.nv | 128 | 74a45ef5 | da01f14684315bfb5c180f0c64a14350c34ae945 | eeprom | 0 | good | - |

### ssridersebc (clon de ssriders)

Sunset Riders (2 Players ver EBC)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064ebc02.8e | 262144 | 9bd7d164 | 492abdaf62fe7cb72b7e53076a05c987503c738a | maincpu | 0 | good | - |
| 064ebc03.8g | 262144 | 40fd4165 | c30d7560aae6e9f0bebe2d6d3e0e11b56634de0c | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_ebc.nv | 128 | 1918e90f | edddbe80a5c9dd64411596b1aa4d7fce7b7090ae | eeprom | 0 | good | - |

### ssridersebd (clon de ssriders)

Sunset Riders (2 Players ver EBD)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064ebd02.8e | 262144 | 8deef9ac | 406ef2b022a59ed958674f432ed50f6ed37fd3c4 | maincpu | 0 | good | - |
| 064ebd03.8g | 262144 | 2370c107 | 85d2bd8dde928f647a5d34ac98d2df2ed559f7a2 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_ebd.nv | 128 | cbc903f6 | 43cb8e7f9b1da05da93878bd236f63036e32e379 | eeprom | 0 | good | - |

### ssridersjac (clon de ssriders)

Sunset Riders (4 Players ver JAC)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064jac02.8e | 262144 | 64a35f6f | 161127360e68054898cbe4d90382cf1682c8870b | maincpu | 0 | good | - |
| 064jac03.8g | 262144 | b5957946 | 432b4bfd93e15f71c910b48deb76d65f30b7ce03 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_jac.nv | 128 | eeb0c55f | 659524bc31eb3568d251c98a554edbea898c1b45 | eeprom | 0 | good | - |

### ssridersjad (clon de ssriders)

Sunset Riders (4 Players ver JAD)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064jad02.8e | 262144 | 13709ee6 | 89f047711c2d978382fa8259d5dba9223a9c96db | maincpu | 0 | good | - |
| 064jad03.8g | 262144 | 2fa32229 | 15027f8903389ddc57ada3f79ee5595520b06936 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_jad.nv | 128 | 8962058c | 2aa470d02c7047c637d216690c281a144b70b4c3 | eeprom | 0 | good | - |

### ssridersjbd (clon de ssriders)

Sunset Riders (2 Players ver JBD)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064jbd02.8e | 262144 | 7acdc1e3 | 09679403abe695758d01fb0161168bc93888f915 | maincpu | 0 | good | - |
| 064jbd03.8g | 262144 | 6a424918 | 3e7a66adc934b1ed4ecd75a36d5a1c133916ac66 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_jbd.nv | 128 | 006200e3 | a6a0640c1a6d69a41db90f1fc935e97f2fa68553 | eeprom | 0 | good | - |

### ssridersuab (clon de ssriders)

Sunset Riders (4 Players ver UAB)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064uab02.8e | 262144 | f1a3c548 | 8977d919f1d0fc3ab6801dd89a81a79e86abca69 | maincpu | 0 | good | - |
| 064uab03.8g | 262144 | 66a61287 | a3defe361a7528ef8c88743355fb4983e3523564 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_uab.nv | 128 | fe08b210 | 151eecde7c3200b6df660502d06e872e5c1d14b0 | eeprom | 0 | good | - |

### ssridersuac (clon de ssriders)

Sunset Riders (4 Players ver UAC)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064uac02.8e | 262144 | 870473b6 | 2e2fd5c6df3fa8da6655699043e08a8f918ef63c | maincpu | 0 | good | - |
| 064uac03.8g | 262144 | eadf289a | 824230714ae0c1d065e83719bb344e76a5ca1fba | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_uac.nv | 128 | 26c8f1a0 | 56b933d61fb3a3da787db8e6714b53178f3c98db | eeprom | 0 | good | - |

### ssridersubc (clon de ssriders)

Sunset Riders (2 Players ver UBC)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064ubc02.8e | 262144 | aca7fda5 | 318fdefbea70724e95f2537b1915bc3a7abbb644 | maincpu | 0 | good | - |
| 064ubc03.8g | 262144 | bb1fdeff | 1b74954258e3e8fdc80dd3c27785c945e57d36f8 | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_ubc.nv | 128 | 31c5504f | fa6ed1860122552e94abb27a6ea75f4cb8054e76 | eeprom | 0 | good | - |

### ssridersuda (clon de ssriders)

Sunset Riders (4 Players ver UDA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 064uda02.8e | 262144 | 5129a6b7 | 8892d7043e7b0aee9eaffde9fa9bfd9bbfb7f15f | maincpu | 0 | good | - |
| 064uda03.8g | 262144 | 9f887214 | f5e22230b7dca42242f3f244e45e67a4bbbdb65f | maincpu | 1 | good | - |
| 064eab04.10e | 131072 | ef2315bd | 2c8b11321cb5fdb78d760fabca666c0d8cc5b298 | maincpu | 80000 | good | 064eab04.10e |
| 064eab05.10g | 131072 | 51d6fbc4 | e80de7d155b7f263c48ef4ae2702059be3c18e76 | maincpu | 80001 | good | 064eab05.10g |
| 064e01.2f | 65536 | 44b9bc52 | 4654d6e14c6956c40a19cb41155accb63f0da338 | audiocpu | 0 | good | 064e01.2f |
| 064e12.16k | 524288 | e2bdc619 | 04449deb267b0beacfa33640b593eb16194aa0d9 | k052109 | 0 | good | 064e12.16k |
| 064e11.12k | 524288 | 2d8ca8b0 | 7c882f79c2402cf75979c681071007d76e4db9ae | k052109 | 2 | good | 064e11.12k |
| 064e09.7l | 1048576 | 4160c372 | 0b36181e5ccd785c7fb89b9f41e458066a42c3b0 | k053245 | 0 | good | 064e09.7l |
| 064e07.3l | 1048576 | 64dd673c | bea4d17a71dd21c635866ee69b4892dc9d0ab455 | k053245 | 2 | good | 064e07.3l |
| 064e06.1d | 1048576 | 59810df9 | a0affc6330bdbfab1447dc0cf13c20ff708c2c71 | k053260 | 0 | good | 064e06.1d |
| ssriders_uda.nv | 128 | 148c6d64 | 38016ba7e29f821a4c0de67a7ddc686d307e4659 | eeprom | 0 | good | - |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 16000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 16 MHz (32 MHz / 2). Cada acceso al bus cuenta 4 ciclos del 68000, sin estados de espera (no se verificaron contra la placa real).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de `ssriders_main_map` de `tmnt2.cpp` de MAME 0.289, leído como datos (no se copia código). Lo que no tiene dispositivo se lee como 0, medido en MAME (`placas/konami-tmnt2/src/kt2_bus.c`).

  | Direcciones | Qué es |
  |---|---|
  | 0x000000-0x0BFFFF | ROM (768 KB, cuatro archivos entrelazados por byte) |
  | 0x104000-0x107FFF | RAM de trabajo, 16 KB |
  | 0x140000-0x140FFF | RAM de la paleta |
  | 0x180000-0x183FFF | RAM de sprites |
  | 0x1C0000-0x1C0007 | Entradas P1 a P4 (lectura) |
  | 0x1C0100 | Monedas y servicio (lectura) |
  | 0x1C0102 | Salida de la EEPROM y vblank (lectura) |
  | 0x1C0200 | EEPROM y control de vídeo (escritura) |
  | 0x1C0300 | Contadores de monedas y atenuación (escritura) |
  | 0x1C0400 | Perro guardián |
  | 0x1C0500-0x1C057F | RAM |
  | 0x1C0800-0x1C0803 | Protección (se lee 0x1C0800) |
  | 0x5A0000-0x5A001F | K053244, sprites |
  | 0x5C0600-0x5C0603 | K053260, puerto del 68000 |
  | 0x5C0604-0x5C0605 | Escritura que pide la IRQ del Z80 |
  | 0x5C0700-0x5C071F | K053251, prioridad y paleta |
  | 0x600000-0x603FFF | K052109, tiles |

- Vector y nivel de la IRQ de vídeo: nivel 4 (la del K052109), autovector 28, vector en 0x70. En `ssriders` el manejador está en 0x001EF2 (medido en MAME). Se pide solo con el bit 2 del registro 0x1D00 del K052109.

## CPU de sonido y chips

- Zilog Z80 (`audiocpu`, cpu): 8000000 Hz.
- YM2151 OPM (`ymsnd`, audio): 3579545 Hz.
- Konami 053260 KDSC (`k053260`, audio): 3579545 Hz.
- Dispositivos según MAME: `m68000`, `z80`, `er5911_8`, `k052109`, `k053244`, `k053251`, `ym2151`, `k053260`.
- Mapa de memoria de la CPU de sonido (`ssriders_audio_map` de `tmnt2.cpp`, leído como datos; el de los chips del 68000 está en «CPU principal»):

  | Direcciones del Z80 | Qué es |
  |---|---|
  | 0x0000-0xEFFF | ROM (`064e01.2f`; `064eaa01.2f` en `ssriderseaa`) |
  | 0xF000-0xF7FF | RAM, 2 KB |
  | 0xF800-0xF801 | YM2151 |
  | 0xFA00-0xFA2F | K053260 |
  | 0xFC00 | Rearme del NMI (baja la línea y la bloquea 4 T) |

- El NMI lo pide el K053260 (pin SH1) y la IRQ, el 68000 con la escritura a 0x5C0604. La IRQ del YM2151 no está conectada. Mezcla de MAME: YM2151 a 1,0 y K053260 a 0,70 por lado; los chips dan 55930 muestras por segundo y la mezcla sale a 48000 Hz ([`nucleos/konami_sonido`](../../nucleos/konami_sonido/PROCEDENCIA.md)). Cómo se reparten el tiempo las dos CPU, en la [ficha de TMNT2](../tmnt2/ficha.md). El juego se congelaba a las 5 h 20 min, sumando el tiempo de las partidas guardadas; se corrigió el 25 de diciembre de 2026 en la placa común (la causa está en la [ficha de TMNT2](../tmnt2/ficha.md)).

## Vídeo

- Pantalla `screen`: raster, 288x224 visibles, rotación 0, 59.185606 Hz.
- Reloj de píxel 6000000 Hz; total 384x264; horizontal visible 16 a 304, vertical visible 16 a 240.
- IRQ de nivel 4 en la línea 240, hasta que el juego la reconoce.
- Perro guardián de 3 s.
- Línea en la que se pide la IRQ de vídeo: la 240, al empezar el vblank. El cuadro dura 270 336 ciclos del 68000 (264 líneas de 1024) y el primer vblank cae a un periodo del reset.
- Chips: K052109 (tiles), K053244/K053245 (sprites), K053251 (prioridad) y paleta de 2048 colores con sombras, resaltes y atenuación (`placas/konami-tmnt2/src/kt2_video.c`; cómo dibuja, en la [ficha de TMNT2](../tmnt2/ficha.md)).

## Almacenamiento

- Según MAME: `er5911_8`.
- Imagen de fábrica que trae el set: `ssriders_eac.nv`.
- Interruptores DIP: ninguno según MAME (los ajustes viven en la EEPROM o no existen).

## Entradas

- Jugadores: 4; monedas: 4; servicio: sí.
- Control `joy`, 8 vías, 2 botones: jugadores 1, 2, 3, 4.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro), la misma en `ssridersrun` (semilla 1, un jugador) y en `mame/entrada.lua`: moneda en los fotogramas 100-102 y cada 500 después; P1 pulsa 8 de cada 40 fotogramas una máscara que rota entre sus seis bits (cuatro direcciones y dos botones); del 800 al 809 pulsa el botón 1, que arranca la partida. Todo se suelta al empezar cada fotograma.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de nivel 4. Un cuadro es una entrada del 68000 a ella.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del vector 0x70; en `ssridersrun`, justo después del paso que atiende la IRQ. La RAM del Z80 (`zram`) es la que MAME tiene en ese momento: la del final de la última franja de tiempo que corrió (`docs/ORACULO.md`).
- Regla para aceptar la IRQ: la misma en el intérprete y en el código recompilado, entre dos instrucciones (`plan_despues`, del planificador común, corre tras cada una en los dos caminos).

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 104000 4000
- spr main 180000 4000
- pal main 140000 1000
- zram audio f000 800

Sin pila: no aplica porque la RAM entera, con las pilas, es la de MAME en todos los cuadros. La de usuario termina en 0x104C00 y la de supervisor en 0x104E00, con 0x200 bytes cada una.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | [`nucleos/m68k`](../../nucleos/m68k/PROCEDENCIA.md) de este repo: copia de `shared/` de retrorecomp, con el guardia de `M68K_INL` anotado como parche | MIT (retrorecomp, mismo titular) | retrorecomp `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` |
| Zilog Z80 | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md): copia sin cambios de `shared/` de retrorecomp | MIT (retrorecomp, mismo titular) | retrorecomp `e6ec57a29983ef8dedec2348b8579d193115470e` |
| YM2151 OPM | [`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md): port a C de ymfm que salió de este juego | BSD-3-Clause (ymfm, Aaron Giles), con su aviso completo | ymfm de MAME 0.289 |
| Konami 053260 KDSC | [`nucleos/k053260`](../../nucleos/k053260/PROCEDENCIA.md): port a C de `k053260.cpp` de MAME, que salió de este juego | BSD-3-Clause (Ernesto Corvi, Alex W. Jackson), con su aviso completo | MAME 0.289 |
| Chips de vídeo y de E/S | Código propio (`placas/konami-tmnt2/src/kt2_io.c`, `kt2_video.c` y `nucleos/konami_sonido`; la protección, en `juegos/ssriders/src/ss_prot.c`), con MAME 0.289 solo como referencia de datos y comportamiento | MIT | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | Código propio (el común, [`placas/comun`](../../placas/comun/README.md), con `placas/konami-tmnt2/src/kt2_load.c`; las tablas de este juego, en `src/kt2_sets.c`); la EEPROM es [`nucleos/er5911`](../../nucleos/er5911/PROCEDENCIA.md) y el SHA-1, [`nucleos/sha1`](../../nucleos/sha1/PROCEDENCIA.md) | MIT | `sunsetriders-arcade-recomp` `e3d0c8d` |
