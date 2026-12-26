# Ficha: tmnt2

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

tmnt2

## Sets

Padre: tmnt2 — Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver UAA) (1991, Konami).
Driver en MAME: `konami/tmnt2.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| tmnt2 | - | 1991 | Konami | 4 | 2 | Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver UAA) |
| tmht22pe | tmnt2 | 1991 | Konami | 2 | 2 | Teenage Mutant Hero Turtles: Turtles in Time (2 Players ver EBA) |
| tmht24pe | tmnt2 | 1991 | Konami | 4 | 2 | Teenage Mutant Hero Turtles: Turtles in Time (4 Players ver EAA) |
| tmnt22pu | tmnt2 | 1991 | Konami | 2 | 2 | Teenage Mutant Ninja Turtles: Turtles in Time (2 Players ver UDA) |
| tmnt24pu | tmnt2 | 1991 | Konami | 4 | 2 | Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver UEA) |
| tmnt2a | tmnt2 | 1991 | Konami | 4 | 2 | Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver ADA) |
| tmnt2o | tmnt2 | 1991 | Konami | 4 | 2 | Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver OAA) |

### tmnt2 (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063uaa02.8e | 131072 | 58d5c93d | 6618678ec2da33d2ee6335cca7c9d49e9148b799 | maincpu | 0 | good | - |
| 063uaa03.8g | 131072 | 0541fec9 | 985364616a95e7dd008b5be02c0f0bf5eef54b3d | maincpu | 1 | good | - |
| 063uaa04.10e | 131072 | 1d441a7d | 97ce51eaf1c7560c19d8453f93ce01b0f71fe36d | maincpu | 40000 | good | - |
| 063uaa05.10g | 131072 | 9c428273 | 92202b6061313e464c2d9760926852b833994d28 | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | - |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | - |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | - |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | - |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | - |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | - |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | - |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | - |
| tmnt2_uaa.nv | 128 | 284357bd | 4f1c78b7cc86379678b1b84bcf59f8599a8c3686 | eeprom | 0 | good | - |

### tmht22pe (clon de tmnt2)

Teenage Mutant Hero Turtles: Turtles in Time (2 Players ver EBA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063eba02.8e | 131072 | 99409094 | 18059da85c59eb6ce193111bb8c7bd6601b1e698 | maincpu | 0 | good | - |
| 063eba03.8g | 131072 | 4d65650f | 95c03b215f1db8377b2f6b4686055fcf0117f878 | maincpu | 1 | good | - |
| 063eba04.10e | 131072 | f6e3b9c7 | 1ad5cb30ad3ef6e2cd954c3e2f1b6775cbf7a676 | maincpu | 40000 | good | - |
| 063eba05.10g | 131072 | 1bad6696 | 8da436bce4cafd9e09e5272f0c1c37395c26ac02 | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | 063b01.2f |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | 063b12.16k |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | 063b11.12k |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | 063b09.7l |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | 063b07.3l |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | 063b10.7k |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | 063b08.3k |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | 063b06.1d |
| tmnt2_eba.nv | 128 | c0a3ed50 | 6deec720c7f1c607740076cb8b5b5becd175aed0 | eeprom | 0 | good | - |

### tmht24pe (clon de tmnt2)

Teenage Mutant Hero Turtles: Turtles in Time (4 Players ver EAA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063eaa02.8e | 131072 | 665a68de | 3cefc2cb0f0a42f1044ef04862669fc7893005da | maincpu | 0 | good | - |
| 063eaa03.8g | 131072 | 7b7fb3af | 1c96283af8fc81c30136dfe2efbd113cb7dd3d66 | maincpu | 1 | good | - |
| 063eaa04.10e | 131072 | 69f38e1d | a63aa86a11f803fa3f07c5eb2fdbdb75bb850d55 | maincpu | 40000 | good | - |
| 063eaa05.10g | 131072 | 818032af | 60d416a58696add58493c0f2297b3a4af5f46d6d | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | 063b01.2f |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | 063b12.16k |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | 063b11.12k |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | 063b09.7l |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | 063b07.3l |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | 063b10.7k |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | 063b08.3k |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | 063b06.1d |
| tmnt2_eaa.nv | 128 | 124af18f | bbd0629663135fc6c08b000b886ea76a96592a9e | eeprom | 0 | good | - |

### tmnt22pu (clon de tmnt2)

Teenage Mutant Ninja Turtles: Turtles in Time (2 Players ver UDA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063uda02.8e | 131072 | aadffe3a | f20eaef64f81b91726675006aa45807b0841f046 | maincpu | 0 | good | - |
| 063uda03.8g | 131072 | 125687a8 | ab8eb954a56cbb18a26af3431aa8d60406ef23b5 | maincpu | 1 | good | - |
| 063uda04.10e | 131072 | fb5c7ded | 322ec2a4a6a2ecea0865bc72b6c1d23e52da33da | maincpu | 40000 | good | - |
| 063uda05.10g | 131072 | 3c40fe66 | d2d1f24bf8ab44d24478f021f0b651095f623860 | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | 063b01.2f |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | 063b12.16k |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | 063b11.12k |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | 063b09.7l |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | 063b07.3l |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | 063b10.7k |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | 063b08.3k |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | 063b06.1d |
| tmnt2_uda.nv | 128 | 44928d33 | 44024927987f6bb8bdac3dbd1fdc81d7b55c0f5a | eeprom | 0 | good | - |

### tmnt24pu (clon de tmnt2)

Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver UEA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063uea02.8e | 131072 | 5eebc67f | dbfbe0bdd40cfb01824d59e9785759ffdfdcba55 | maincpu | 0 | good | - |
| 063uea03.8g | 131072 | 1b956869 | 3cea77c8b6ca93899a044c28a45f5966937b7df7 | maincpu | 1 | good | - |
| 063uea04.10e | 131072 | e13d93a6 | 7297a4c19d1e338fa41a3983bb9179a6c3cd6ea4 | maincpu | 40000 | good | - |
| 063uea05.10g | 131072 | a3a1f5ea | 6d869a8ba457c40928ca0bcf3e5b7a436faa185c | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | 063b01.2f |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | 063b12.16k |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | 063b11.12k |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | 063b09.7l |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | 063b07.3l |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | 063b10.7k |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | 063b08.3k |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | 063b06.1d |
| tmnt2_uea.nv | 128 | 4f086faa | de5395737173a6b12ab0cab33f42c44151ceff89 | eeprom | 0 | good | - |

### tmnt2a (clon de tmnt2)

Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver ADA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063ada02.8e | 131072 | 4f11b587 | 111051da23ce7035405b4d12c0f18dcc1d6c8ddc | maincpu | 0 | good | - |
| 063ada03.8g | 131072 | 82a1b9ac | 161e8fd33e0e5c9349fec98b02225ed37578e488 | maincpu | 1 | good | - |
| 063ada04.10e | 131072 | 05ad187a | 27a36a02ef792d87ffa2364537c42b6c50d6e4f0 | maincpu | 40000 | good | - |
| 063ada05.10g | 131072 | d4826547 | ffee07be64469fa386a0979352b4fe20c352fee4 | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | 063b01.2f |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | 063b12.16k |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | 063b11.12k |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | 063b09.7l |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | 063b07.3l |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | 063b10.7k |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | 063b08.3k |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | 063b06.1d |
| tmnt2_ada.nv | 128 | 063068a0 | c1da5319428fd8fb60305a2d7cc166596b2fe5a4 | eeprom | 0 | good | - |

### tmnt2o (clon de tmnt2)

Teenage Mutant Ninja Turtles: Turtles in Time (4 Players ver OAA)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 063oaa02.8e | 131072 | 07067dbf | 3ffd6f09b24dfd9a403097cbba19ae7b51110dc5 | maincpu | 0 | good | - |
| 063oaa03.8g | 131072 | b0fadf6b | 8dde410d323dd6dd5b08b32b5363875782b45191 | maincpu | 1 | good | - |
| 063oaa04.10e | 131072 | b5eb7c49 | 72193d8a334f22cf7a617e42eaebce45b8eb83f2 | maincpu | 40000 | good | - |
| 063oaa05.10g | 131072 | bd4dcca4 | 3b47c086fccefe172746c00af88e1f98914c6567 | maincpu | 40001 | good | - |
| 063b01.2f | 65536 | 364f548a | e0636e27d4fc48b2ccb1417b63d2b68d9e272c06 | audiocpu | 0 | good | 063b01.2f |
| 063b12.16k | 524288 | d3283d19 | 49e4daa9cbe4d99bf71fcee6237cb434a0d55312 | k052109 | 0 | good | 063b12.16k |
| 063b11.12k | 524288 | 6ebc0c15 | e6848405076937fbf8ec6d318293a0ff922725f4 | k052109 | 2 | good | 063b11.12k |
| 063b09.7l | 1048576 | 2d7a9d2a | a26f9c1a07152bc8c7bcd797d4485bf848f5e2a0 | k053245 | 0 | good | 063b09.7l |
| 063b07.3l | 1048576 | d9bee7bf | 7bbb65138fbd216b80412783e6f0072742101440 | k053245 | 2 | good | 063b07.3l |
| 063b10.7k | 524288 | f2dd296e | a2aad10bfb0904dd73c2ee11049648c94de7f4d5 | k053245 | 200000 | good | 063b10.7k |
| 063b08.3k | 524288 | 3b1ae36f | 9e69cae8b517497ac77c4d148f56f2bb6a23de89 | k053245 | 200002 | good | 063b08.3k |
| 063b06.1d | 2097152 | 1e510aa5 | 02b9bd6bb6b098026a620e4d671c40a31ad9e318 | k053260 | 0 | good | 063b06.1d |
| tmnt2_oaa.nv | 128 | e3858340 | 6bac93b5485d68dfd2e15615fa7e95d631e9bf67 | eeprom | 0 | good | - |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 16000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 16 MHz, el del 68000 (`32_MHz_XTAL / 2` en `tmnt2_state::tmnt2`). Cada acceso al bus cuenta 4 ciclos del 68000, y el mapa de MAME no declara estados de espera para el 68000; los ciclos contra MAME se miden en G2 (G2.2).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): el de `tmnt2_main_map` de `tmnt2.cpp` de MAME 0.289, leído como datos (no se copia código). Las direcciones sin dispositivo se leen como 0 (medido en MAME: 0x100000, 0x103FFE, 0x108000, 0x110000, 0x200000, 0x400000, 0x800000 y 0xFFFFFE, en palabra y en byte, en los 7 sets).

  | Direcciones | Qué es (según MAME) | Compuerta |
  |---|---|---|
  | 0x000000-0x0FFFFF | ROM. Los cuatro archivos de 128 KB entrelazados por byte (`ROM_LOAD16_BYTE`) llenan 0x000000-0x07FFFF; de 0x080000 a 0x0FFFFF la ventana se lee como 0. La ROM del 68000 entrelazada por el cargador es, byte a byte, la que ve MAME en los 7 sets | G1 (hecha) |
  | 0x104000-0x107FFF | RAM de trabajo, 16 KB | G1 (hecha) |
  | 0x140000-0x140FFF | RAM de la paleta (cada escritura pasa por `palette_device::write16`) | G4 |
  | 0x180000-0x183FFF | RAM de sprites (la escritura pasa por `k053245_scattered_word_w`) | G4 |
  | 0x1C0000-0x1C0007 | Entradas P1, P2, P3 y P4 (lectura, una palabra cada una) | G2 |
  | 0x1C0100 | Monedas y servicio (`COINS`, lectura) | G2 |
  | 0x1C0102 | Salida de la EEPROM (DO) y su listo (lectura) | G2 |
  | 0x1C0200 | EEPROM (DI, CS y reloj) y control de vídeo: atenuación de la paleta y banco de la ROM de sprites (escritura, byte bajo) | G2 |
  | 0x1C0300 | Contadores de monedas, lectura de la ROM de caracteres por la RAM de vídeo y atenuación (escritura, byte bajo) | G2 |
  | 0x1C0400 | Perro guardián (lectura y escritura) | G2 |
  | 0x1C0500-0x1C057F | RAM («TMNT2 only (1J) unknown, mostly blit offsets» en MAME) | G2 |
  | 0x1C0800-0x1C081F | Chip de protección 053990: **solo escritura** en este mapa (`tmnt2_prot_w`); Sunset, en cambio, lo lee en 0x1C0800 | G2 |
  | 0x5A0000-0x5A001F | K053244, sprites (palabra) | G4 |
  | 0x5C0600-0x5C0603 | K053260, puerto del 68000 (carril bajo) | G5 |
  | 0x5C0604-0x5C0605 | Escritura que pide la IRQ del Z80 (`ssriders_soundkludge_w`) | G5 |
  | 0x5C0700-0x5C071F | K053251, prioridad y paleta (escritura, carril bajo) | G4 |
  | 0x600000-0x603FFF | K052109, tiles (palabra) | G4 |

  Donde no hay dispositivo se lee 0, como en MAME, y se cuenta (`placas/konami-tmnt2/src/kt2_bus.c`). La ventana de ROM es de 1 MB, no de 768 KB como en Sunset (`0x000000-0x0BFFFF`).
- Vector y nivel de la IRQ de vídeo: **nivel 4**, autovector 28 (el vector está en 0x70), la IRQ del K052109 (`irq_handler` apunta a `M68K_IRQ_4` en `tmnt2_state::tmnt2`), como en Sunset. Medido en la ROM de los 7 sets: el vector 28 apunta a 0x003C42 (`tmnt2` y `tmnt2o`), 0x003C76 (`tmht22pe`), 0x003C40 (`tmht24pe`), 0x003C5E (`tmnt22pu`), 0x003C6E (`tmnt24pu`) y 0x003DD0 (`tmnt2a`), y el vector 29 (nivel 5) es 0 en todos. SSP y PC de reset: 0x104B00 y 0x001000 en los 7 sets. En qué línea del cuadro se pide la IRQ se mide en G2 (campo «Vídeo»).

## CPU de sonido y chips

- Zilog Z80 (`audiocpu`, cpu): 8000000 Hz.
- YM2151 OPM (`ymsnd`, audio): 3579545 Hz.
- Konami 053260 KDSC (`k053260`, audio): 3579545 Hz.
- Dispositivos según MAME: `m68000`, `z80`, `er5911_8`, `k052109`, `k053244`, `k053251`, `ym2151`, `k053260`.
- Mapa de memoria de la CPU de sonido (`ssriders_audio_map` de `tmnt2.cpp` de MAME 0.289, leído como datos; el mapa de los chips que cuelgan del 68000 está en «CPU principal»):

  | Direcciones del Z80 | Qué es | Compuerta |
  |---|---|---|
  | 0x0000-0xEFFF | ROM (`063b01.2f`, 64 KB; el Z80 ve los primeros 0xF000 bytes) | G5 |
  | 0xF000-0xF7FF | RAM, 2 KB | G5 |
  | 0xF800-0xF801 | YM2151 (lectura y escritura) | G5 |
  | 0xFA00-0xFA2F | K053260 (lectura y escritura) | G5 |
  | 0xFC00 | Escritura `sound_arm_nmi_w`: baja la NMI y la bloquea 4 ciclos del Z80 | G5 |

  La NMI la pide el K053260 (su salida SH1 → `z80_nmi_w`); la IRQ (IM 1, mantenida hasta que el Z80 la acepta) la pide el 68000 con la escritura a 0x5C0604. El comentario de `tmnt2_state::tmnt2` dice que el reloj del Z80 es el correcto pero que hay 1 ciclo de espera por acceso a ROM y RAM que MAME no emula (el test de ROM termina en 02 en vez de 00). Mezcla de MAME: YM2151 a 1,0 y K053260 a 0,75 por lado.
- **Modelo propio ([`nucleos/konami_sonido`](../../nucleos/konami_sonido/PROCEDENCIA.md)):** el de `ss_sonido.c` de Sunset Riders (mismo titular y licencia), con lo que cambia en este arcade: la mezcla (0,75 y no 0,70) y las muestras (2 MB). **Sin la espera de ROM y RAM:** como MAME, el Z80 no la cuenta (así que lo medido es contra MAME, no contra la placa real). El 68000 y el Z80 se reparten el tiempo como en MAME, en franjas que acaban en el vblank y en cada disparo del K053260: en cada una corre primero el 68000 y luego el Z80, y los dos terminan la instrucción que cruza el límite. Los accesos del Z80 a los chips llevan el ciclo de máquina en que caen. El YM2151 y el K053260 generan una muestra cada 64 ciclos de su reloj (3,579545 MHz: 55930 por segundo), y 50 veces por segundo se mezclan y pasan a 48000 Hz con el remuestreo de MAME (`nucleos/remuestreo`). Los temporizadores A y B del YM2151 y su indicador de ocupado son los de `nucleos/ym2151`; su IRQ no está conectada (MAME no le pone `irq_handler`). El temporizador del K053260 dispara cada 16 ticks de su reloj y su pin SH1 sube cada 4 disparos; tras el reinicio la línea del NMI queda activa (MAME, `machine_reset`: «Z80 _NMI goes low at same time as reset»), así que el K053260 no puede dar un flanco hasta que el Z80 escribe 0xFC00 por primera vez; cada escritura a 0xFC00 la libera y la bloquea 4 T, y el siguiente flanco de SH1 pide un NMI y vuelve a activarla.
- **Medido contra MAME 0.289 (25 de diciembre de 2026):** en 6000 cuadros con la entrada de la ficha, la RAM del Z80 (`zram`) y todas las escrituras del Z80 al YM2151, al K053260 y a 0xFC00 son las de MAME, en orden, valor y cuadro, y el WAV no difiere en ninguna de sus 10 095 362 muestras. Los demás sets y las partidas, en `ESTADO.md`. La suma de la mezcla es en `float`: compilada con FMA (`-march=native`) cambia en 1 alguna muestra.
- **La carrera del NMI (G6).** El programa del sonido libera el NMI con `LD (0xFC00),A`, apaga las interrupciones y hace `HALT` esperando el siguiente. Si la escritura se fecha al empezar la instrucción, una subida de SH1 anterior a ella parece posterior: el NMI entra antes del `HALT`, nadie vuelve a liberar la línea y el Z80 se queda dormido para siempre (a los 80 s de una partida moría el audio). La escritura cuenta en el ciclo en que cae; dos pruebas en C (`test_tmnt2.c`) lo fijan, con la línea activa y libre.
- **Corrección del 25 de diciembre de 2026: el juego se congelaba a las 5 h 20 min.** El instante de cada disparo del K053260 salía de la cuenta de disparos, que es de 32 bits: al dar la vuelta (2^32 disparos, 19 198 s) volvía al del encendido y el Z80 no terminaba de ponerse al día. El tiempo se cuenta desde el encendido y una partida guardada sigue su cuenta, así que también pasaba sumando sesiones. Ahora cada disparo sale del anterior (`disparo_siguiente`), y ni la cuenta de muestras ni los temporizadores del YM2151 usan ya el producto «ciclos × reloj del chip», que pasa de 64 bits a las 89 h 28 min. `t_tiempo_largo` (`test_tmnt2.c`) corre el mismo rato al principio y después de 5, 89 y 1800 horas, y con la cuenta dando la vuelta, y exige que salga igual; con las ROM se comprobó lo mismo, a mitad de partida, en `tmnt2` y en `ssriders`.
- Chips y sus mapas: el K053260 lee sus muestras de `063b06.1d` (2 MB); el K052109 y el K053245 (sus mapas, en la parte de vídeo) leen los gráficos de `063b12.16k`, `063b11.12k` (tiles) y `063b09.7l`, `063b07.3l`, `063b10.7k`, `063b08.3k` (sprites); la EEPROM es un ER5911 de 8 bits (128 bytes, `tmnt2_<versión>.nv` en cada set).

## Vídeo

- Pantalla `screen`: raster, 304x224 visibles, rotación 0, 59.185606 Hz.
- Reloj de píxel 6000000 Hz; total 384x264; horizontal visible 8 a 312, vertical visible 16 a 240.
- IRQ de nivel 4 en la línea 240, hasta que el juego la reconoce.
- Perro guardián de 3 s.
- Línea en la que se pide la IRQ de vídeo: **la 240** (`vbstart`), al empezar el vblank, solo si el juego tiene puesto el bit 2 del registro 0x1D00 del K052109 (la escritura a 0x603A00; MAME: `irq_handler` → nivel 4); el juego la reconoce bajando ese bit en su manejador. El cuadro dura 270 336 ciclos del 68000 (264 líneas de 1024) y el primer vblank cae a un periodo del reset, no a las 240 líneas: las 24 líneas anteriores al «cuadro 0» son el final del vblank del cuadro anterior. El juego habilita la IRQ en el fotograma 224 (medido en `tmnt2`) y desde entonces hay una por fotograma: los 7 sets dan 600 entradas en 825 fotogramas.
- Bit NVBLK (bit 3 de 0x1C0102, activo bajo): MAME lo da en 0 durante el vblank, que va **desde la línea 240 hasta la línea 16 del cuadro siguiente** (`vbstart` 240, `vbend` 16), no solo desde la 240. Medido: las primeras lecturas del arranque lo dan en 0 hasta pasar la línea 16 (con el vblank que empezara en la 240, 9 de las 64 primeras lecturas daban otro valor).
- La IRQ llega casi siempre en un bucle de espera de tres instrucciones (0x00146C-0x001474). El 68000 la ve en la misma instrucción que en MAME y la entrada dura lo mismo (`nucleos/m68k_placa/m68k_tiempo.h`): en 1500 fotogramas, cada lectura del vector y cada toque al perro guardián caen en los ciclos de MAME, con una diferencia constante (se anotan al terminar el acceso y MAME, al empezarlo).
- **Chips y dibujo (G4):** K052109 (tres capas de tiles de 8x8 y 4 bits, de la ROM de tiles de 1 MB), K053244/K053245 (hasta 128 sprites de 16x16 con tamaño de 1 a 4 bloques en cada dirección, zoom, espejos, volteos y sombra, de la ROM de sprites de 4 MB, con la mitad de arriba vacía), K053251 (bases de color y orden de las capas) y la paleta xBGR_555 de 2048 colores con las sombras, los resaltes y la atenuación de la placa (bits de 0x1C0200 y 0x1C0300 y el registro 5 del K053251). En MAME `tmnt2_state` hereda el vídeo de `ssriders_state`: los callbacks, la mezcla y la atenuación son los mismos que en Sunset Riders, y el dibujo de `kt2_video.c` parte del de `ss_video.c` de Sunset. Las ROM se cargan como `ROM_LOAD32_WORD` (`tmnt2_cargar_graficos`: seis archivos con tamaño, CRC-32 y SHA-1).
- **Área visible:** 304 x 224, desde la columna 8 y la línea 16 del cuadro de la placa (`set_raw(…, 384, 0 + 8, 320 - 8, 264, 16, 240)`; Sunset Riders empieza en la 16 y mide 288). Las posiciones de las capas y de los sprites son las mismas en coordenadas del cuadro de la placa: con el origen en la columna 16 la imagen salía 8 píxeles desplazada.
- **Búfer de sprites:** el K053245 solo ve 0x800 de los 0x4000 bytes de la RAM de sprites (a la CPU le llegan todos; A1, A5 y A6 no llegan al chip): la palabra i del chip es la palabra `((i & 7) << 1) | ((i >> 3) << 6)` de la RAM. El chip dibuja de un búfer que se llena al tocar el registro 6 del K053244 (0x5A000C, byte alto: copia la RAM; la lectura también copia) y cuyo registro 7 (byte bajo) limpia la palabra 0 de cada sprite.
- **Protección 053990 (0x1C0800-0x1C081F, solo escritura):** el juego deja los parámetros y, al escribir la palabra 12 (0x1C0818) con el byte alto y con la orden 0x82 en el byte alto de la palabra 8 (0x1C0810), el chip arma un sprite en la RAM de sprites: lee 4 palabras de origen (código, banderas, x local, y local), 24 palabras de variables del objeto (banderas, x, y y z globales y los dos zooms) y escribe 5 palabras del sprite de destino. Es la simulación de MAME (`tmnt2_prot_w`): su curva de zoom es una aproximación de la del chip real (MAME lo dice), así que lo que se comprueba es que salga lo mismo que en MAME. El juego la dispara unas 47 000 veces en 6000 fotogramas y se ignoran otras 130 000 escrituras de esa palabra con otra orden.
- **Lo que no se dibuja** (`tmnt2run --png` lo cuenta y no pasó en ninguna prueba): la imagen volteada, el scroll por filas y por columnas a la vez y el RMRD (leer la ROM de tiles a través de la RAM del K052109).
- **Medido contra MAME 0.289 (25 de diciembre de 2026), píxel a píxel:** los 600 primeros fotogramas, uno por uno (la autoprueba incluida); 180 capturas de `--juego` y 180 de `--avanzar`, una cada 50 fotogramas hasta el 9000; y las **36 de 36** combinaciones forzadas de atenuado, sombra y resalte (`mame/variantes.lua`). Todas iguales. La RAM de sprites es la de MAME en los 6000 cuadros del volcado, que prueba la protección. Los demás sets, en `ESTADO.md`.
- **El dibujo sigue al haz.** Cuando el juego escribe un tile, MAME dibuja con lo que había las líneas que el haz ya terminó; los sprites y las prioridades son los de ese momento, el scroll es el del principio del cuadro, y la paleta y la atenuación, las del vblank para toda la imagen. Solo se nota si una pantalla se redibuja a media imagen, como en la autoprueba: antes de hacerlo así, 8 de los 300 primeros fotogramas salían distintos.
- **Los sprites se dibujan de adelante hacia atrás:** cada píxel opaco ocupa su lugar aunque lo tape una capa. La sombra no lo ocupa: un sprite de detrás la borra, salvo que él también dé sombra. Un sprite con zoom y volteo se muestrea desde el otro extremo del destino, no como «15 menos el píxel del sentido normal».

## Almacenamiento

- Según MAME: `er5911_8`.
- Imagen de fábrica que trae el set: `tmnt2_uaa.nv`.
- Interruptores DIP: ninguno según MAME (los ajustes viven en la EEPROM o no existen). El servicio es el bit 7 de 0x1C0102 (activo bajo).
- Cableado de la EEPROM (ER5911 de 8 bits, 128 celdas): DI, CS y CLK en los bits 0, 1 y 2 del byte bajo de 0x1C0200 y DO y RDY en los bits 0 y 1 de 0x1C0102. Empieza bloqueada (sin EWEN no se graba) y se reinicia con la placa.
- **Estado inicial (G2.1):** la imagen de fábrica de cada set (su `.nv`, cargada y verificada por tamaño, CRC-32 y SHA-1) y la RAM, la paleta y las demás memorias a cero. Medido en MAME 0.289 con una carpeta de trabajo nueva (sin `nvram`): las 64 primeras lecturas de 0x1C0100-0x1C0103 son idénticas en los 7 sets, y el juego manda al puerto de la EEPROM (0x1C0200) el mismo flujo de escrituras en MAME y en `tmnt2run`, bit a bit (unas 11 900 en las primeras 600 entradas a la IRQ, casi todas del arranque).

## Entradas

- Jugadores: 4; monedas: 4; servicio: sí.
- Control `joy`, 8 vías, 2 botones: jugadores 1, 2, 3, 4.
- Puertos (activos bajos, 1 = sin pulsar): P1 a P4 en 0x1C0000, 0x1C0002, 0x1C0004 y 0x1C0006 (el byte bajo; el alto vale 0); monedas y servicios en 0x1C0100 (`COINS`: bits 0-3 monedas 1-4, bits 4-7 servicios 1-4). En el set padre y en los sets de 4 jugadores el mapa de MAME es `ssridr4p`/`ssrid4ps`; los de 2 jugadores, `ssriders` (monedas 3 y 4 y sus servicios no hacen nada).
- Entrada de prueba del oráculo: la misma en `mame/volcado_cuadros.lua` y en `tmnt2run` (`entrada()`), por **fotograma de vídeo k** (no por entrada a la IRQ). **Moneda 1:** pulsada los fotogramas k con k mod 500 entre 100 y 102. **P1:** los seis bits que tiene su puerto (cuatro direcciones y dos botones), con todo suelto al empezar cada fotograma; se pulsa el bit `((k / 40) * 7 + 1) mod 8` (si es el 6 o el 7, ninguno) los fotogramas con k mod 40 menor que 8; y en los fotogramas 800 a 809, el bit 0x10 fijo. P2 a P4, sin tocar. Medido en G4 con las capturas de MAME: esta entrada sí arranca la partida (el botón 1 de los fotogramas 800 a 809; en `tmnt2`, `P1` solo trae cuatro direcciones y dos botones): el noticiero de April hacia el fotograma 900, «SCENE 1» hacia el 1250 y el nivel 1 con Leonardo desde el 1500. Los cuadros comparados con MAME (1500 en `tmnt2` y 600 en los demás sets) son los que salen con esas monedas y botones.
- **Controles de cada set (G6, leídos de los puertos en MAME):** `tmnt2` y `tmht24pe` (`ssridr4p`) no tienen Start: la partida se arranca con el botón 1; `tmnt2a`, `tmnt2o` y `tmnt24pu` (`ssrid4ps`) tienen Start por jugador (bit 7 de su puerto) y 4 jugadores; `tmht22pe` y `tmnt22pu` (`ssriders`), Start y solo 2 jugadores (P3, P4 y las monedas y servicios 3 y 4 sin cablear). En `src/kt2_sets.c`: `kt2_controles_de_set`; una prueba la compara con MAME al jugar.
- **Entradas de partida (G6):** `tmnt2run --avanzar` (camina a la derecha atacando, salta, sube y baja, se vuelve un momento hacia atrás y, con Start, lo pulsa a ratos) y `--juego` (al azar), con `--jugadores N` y una moneda por jugador; las mismas reglas están en `mame/volcado_cuadros.lua` (`MAME_ENTRADA=avanzar|azar`, `MAME_JUGADORES`, `MAME_SEMILLA`). Con `--avanzar` un jugador termina el nivel 1 (con su jefe, Baxter) y entra en el 2 hacia el fotograma 24 700.
- **Nivel:** la palabra de la RAM en `0x104095` vale 0 en el primer nivel y 1 en el segundo (medido en MAME cada 250 cuadros de la partida larga; `tmnt2run --ram-final ARCHIVO` la guarda).
- **EEPROM en una partida:** el juego la lee (264 lecturas en 30 000 cuadros) y **no la escribe** en ninguna corrida de prueba de los 7 sets; la que deja MAME al salir es la misma que la nuestra. Por eso no hay tabla de récords que persistir.
- **Teclado y mandos (G7):** los de la ventana común ([`frontal/README.md`](../../frontal/README.md)). `driver.c` conecta solo los jugadores y el Start del set (`tmnt2_controles_de_set`).
- **Estado guardado (G7, `placas/konami-tmnt2/src/kt2_estado.c`):** la placa entera menos las ROM y los punteros, con versión, tamaño, CRC-32 del programa y del contenido; se guarda entre dos cuadros. No sirve entre versiones del programa ni entre sets. El renderizador no forma parte: toma sus fotos en el cuadro siguiente.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: **la de nivel 4** (la del K052109, autovector 28, vector en 0x70). Un cuadro es una entrada del 68000 a ella; el número cuenta esas entradas desde 1 y los eventos anteriores a la primera llevan cuadro 0 (el primer cuadro llega en el fotograma 224).
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura de 16 bits del vector (0x70) con el PC en 0x70 (`install_read_tap` sobre 0x70-0x71, con la máscara 0xFFFF; otras lecturas de 0x70, como las de un bucle de suma de comprobación de la ROM, no cuentan); en `tmnt2run`, justo después del paso del 68000 que atiende la IRQ (el que llama a `m68k_int_ack` y apila SR y PC). La RAM del Z80 es la que MAME tiene en ese momento: la del final de la última franja de tiempo que corrió (`docs/ORACULO.md`). Un evento del Z80 que ocurre entre la entrada `n` y la `n + 1` lleva el cuadro `n`.
- **Regla para aceptar la IRQ (G3):** la misma en el intérprete y en el código recompilado, entre dos instrucciones y nunca por bloque. La placa se pone al día después de cada instrucción (`plan_despues`, del planificador común: vblank, IRQ, watchdog y muestra del oráculo) en los dos caminos: el intérprete la llama desde `m68k_run` y el código generado desde la macro `AFTER` (`placas/comun/src/planificador_recomp.h`), que además lo saca de su función en cuanto el 68000 tiene una IRQ que su máscara deja pasar; la entrada a la IRQ (apilar SR y PC, saltar al vector) y la muestra las hace el mismo bucle (`m68k_run_hybrid`) en los dos casos. Medido con `tmnt2run --medir-irq`: el ciclo y el PC de cada entrada a la IRQ son idénticos en los dos caminos, y los volcados son idénticos byte a byte (ver `ESTADO.md`).

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 104000 4000
- spr main 180000 4000
- pal main 140000 1000
- zram audio f000 800

Sin pila: no aplica porque la RAM entera, con las pilas, es la de MAME en todos los cuadros. La de usuario termina en 0x104900 y la de supervisor en 0x104B00, con 0x200 bytes cada una; el manejador de la IRQ guarda además los registros en 0x104440-0x10447B.

- **`spr`:** la RAM de sprites, que arma la protección 053990.
- **`zram`:** la RAM del Z80 (0xF000-0xF7FF, 2 KB), de la fuente `audio`, hasta donde MAME lo tiene cuando el 68000 lee el vector (`kt2_sonido_foto`).

## Procedencia

Desde el 23 de diciembre de 2026 la placa de TMNT2 y la de Sunset Riders son una sola, `placas/konami-tmnt2/`. Los
`ss_*.c` que se citan abajo son los archivos de Sunset de los que partió cada parte.

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | [`nucleos/m68k`](../../nucleos/m68k/PROCEDENCIA.md) de este repo: copia de `shared/` de retrorecomp, con el guardia de `M68K_INL` anotado como parche | MIT (retrorecomp, mismo titular) | retrorecomp `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` (19 de octubre de 2026); arcade-recomp #22 (`2598cd6`) |
| Zilog Z80 | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) de este repo: copia sin cambios de `shared/` de retrorecomp (solo el intérprete; el bus lo pone `nucleos/konami_sonido`) | MIT (retrorecomp, mismo titular) | retrorecomp `e6ec57a29983ef8dedec2348b8579d193115470e`; arcade-recomp #20 (`ef1aa97`) |
| YM2151 OPM | [`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md) de este repo (G5): el port a C de ymfm que llevan Sunset y Simpsons, copiado de Sunset (`ss_opm.c`) con el respaldo de MSVC de Simpsons, y sus timers, estado y ocupado (`opm_temporizadores.c`) | BSD-3-Clause (ymfm, Aaron Giles), con su aviso completo | Sunset `86f05bd1082aa87d767168cbbb7f5b0130e11c7d` (blob de `ss_opm.c` `7e5c4b9137e3911952208680aed220cfb27b33fc`); ymfm de MAME 0.289 (no se leyó); arcade-recomp #29 (G5 de TMNT2) |
| Konami 053260 KDSC | [`nucleos/k053260`](../../nucleos/k053260/PROCEDENCIA.md) de este repo: port a C de `k053260.cpp` de MAME 0.289, con la ROM de muestras como parámetro (2 MB en TMNT2; se usa en G5) | BSD-3-Clause (Ernesto Corvi, Alex W. Jackson), con su aviso completo | MAME 0.289; arcade-recomp #17 (`7b4004a`) |
| Sonido de la placa (el bus del Z80, los latches con el 68000, el NMI del K053260 y la mezcla) | Código propio de este repo ([`nucleos/konami_sonido`](../../nucleos/konami_sonido/PROCEDENCIA.md)): el modelo de `ss_sonido.c` de Sunset Riders (mismo titular y licencia) con lo de este arcade (mezcla 0,75, muestras de 2 MB), con MAME 0.289 (`tmnt2.cpp`: `ssriders_audio_map`, `sound_arm_nmi_w`, `z80_nmi_w`, `machine_reset` y la configuración de `tmnt2_state::tmnt2`) solo como referencia de datos y comportamiento; no se copia su código | MIT (este repo) | MAME 0.289 como referencia |
| Chips de E/S (entradas, monedas, EEPROM y perro guardián) y de vídeo (K052109, K053244/K053245, K053251) | Código propio de este repo (`kt2_io.c`, `kt2_placa.c` y, en G4, `kt2_video.c`), con MAME 0.289 (`tmnt2.cpp` y los dispositivos que usa) solo como referencia de datos y comportamiento; no se copia su código. El dibujo parte de `ss_video.c` de Sunset Riders (mismo titular y licencia), que ya salía idéntico a MAME con el mismo hardware | MIT (este repo) | MAME 0.289 como referencia |
| Chip de protección 053990 | Código propio de este repo (`tmnt2_prot.c`), escrito de nuevo a partir del comportamiento de `tmnt2_prot_w` de MAME 0.289 (el orden de las operaciones, las máscaras y la curva de zoom; las constantes de la curva —1,891292, 599,250121 y 0x4F00— son datos de MAME). MAME lo llama simulación y su curva una aproximación de la del chip real | MIT (este repo) | MAME 0.289 como referencia |
| Driver y estado guardado (G7: `driver.c`, `kt2_estado.c`; la ventana es la común, `frontal/`) | Código propio de este repo; el estado sigue el patrón de `ss_estado.c` de Sunset Riders (mismo titular y licencia). La placa solo usa la biblioteca estándar de C | MIT (este repo) | Sunset `86f05bd1082aa87d767168cbbb7f5b0130e11c7d` |
| Cargador de sets y EEPROM | Código propio de este repo: el común ([`placas/comun`](../../placas/comun/README.md)) con `placas/konami-tmnt2/src/kt2_load.c` (las tablas de este juego, en `juegos/tmnt2/src/kt2_sets.c`); salió del patrón de `ss_load.c` de Sunset (tabla de tamaños, CRC-32 y SHA-1 de MAME). El SHA-1 es [`nucleos/sha1`](../../nucleos/sha1/PROCEDENCIA.md) | MIT (este repo; `sha1` es de retrorecomp, mismo titular) | Este repo (G1); retrorecomp `5ba5ae2ac22db1c28ff2ba7958d28154b9764b1f` para `sha1` |
