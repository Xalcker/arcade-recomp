# Ficha: ddragon2

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

ddragon2

## Sets

Padre: ddragon2 — Double Dragon II: The Revenge (World) (1988, Technos Japan).
Driver en MAME: `technos/ddragon.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| ddragon2 | - | 1988 | Technos Japan | 2 | 3 | Double Dragon II: The Revenge (World) |
| ddragon2bl | ddragon2 | 1988 | bootleg | 2 | 3 | Double Dragon II: The Revenge (US, bootleg) |
| ddragon2j | ddragon2 | 1988 | Technos Japan | 2 | 3 | Double Dragon II: The Revenge (Japan) |
| ddragon2u | ddragon2 | 1988 | Technos Japan | 2 | 3 | Double Dragon II: The Revenge (US) |

### ddragon2 (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 26a9-04.bin | 32768 | f2cfc649 | d3f1e0bae02472914a940222e4f600170a91736d | maincpu | 8000 | good | - |
| 26aa-03.bin | 32768 | 44dd5d4b | 427c4e419668b41545928cfc96435c010ecdc88b | maincpu | 10000 | good | - |
| 26ab-0.bin | 32768 | 49ddddcd | 91dc53718d04718b313f23d86e241027c89d1a03 | maincpu | 18000 | good | - |
| 26ac-0e.63 | 32768 | 57acad2c | 938e2a78af38ecd7e9e08fb10acc1940f7585f5e | maincpu | 20000 | good | - |
| 26ae-0.bin | 65536 | ea437867 | cd910203af0565f981b9bdef51ea6e9c33ee82d3 | sub | 0 | good | - |
| 26ad-0.bin | 32768 | 75e36cd6 | f24805f4f6925b3ac508e66a6fc25c275b05f3b9 | soundcpu | 0 | good | - |
| 26a8-0e.19 | 65536 | 4e80cd36 | dcae0709f27f32effb359f6b943f61b102749f2a | chars | 0 | good | - |
| 26j0-0.bin | 131072 | db309c84 | ee095e4a3bc86737539784945decb1f63da47b9b | sprites | 0 | good | - |
| 26j1-0.bin | 131072 | c3081e0c | c4a9ae151aae21073a2c79c5ac088c72d4f3d9db | sprites | 20000 | good | - |
| 26af-0.bin | 131072 | 3a615aad | ec90a35224a177d00327de6fd1a299df38abd790 | sprites | 40000 | good | - |
| 26j2-0.bin | 131072 | 589564ae | 1e6e0ef623545615e8409b6d3ba586a71e2612b6 | sprites | 60000 | good | - |
| 26j3-0.bin | 131072 | daf040d6 | ab0fd5482625dbe64f0f0b0baff5dcde05309b81 | sprites | 80000 | good | - |
| 26a10-0.bin | 131072 | 6d16d889 | 3bc62b3e7f4ddc3200a9cf8469239662da80c854 | sprites | a0000 | good | - |
| 26j4-0.bin | 131072 | a8c93e76 | 54d64f052971e7fa0d21c5ce12f87b0fa2b648d6 | tiles | 0 | good | - |
| 26j5-0.bin | 131072 | ee555237 | f9698f3e57f933a43e508f60667c860dee034d05 | tiles | 20000 | good | - |
| 26j6-0.bin | 131072 | a84b2a29 | 9cb529e4939c16a0a42f45dd5547c76c2f86f07b | oki | 0 | good | - |
| 26j7-0.bin | 131072 | bc6a48d5 | 04c434f8cd42a8f82a263548183569396f9b684d | oki | 20000 | good | - |
| 21j-k-0 | 256 | fdb130a9 | 4c4f214229b9fab2b5d69c745ec5428787b89e1f | proms | 0 | good | - |
| prom.16 | 512 | 46339529 | 64f4c42a826d67b7cbaa8a23a45ebc4eb6248891 | proms | 100 | good | - |

### ddragon2bl (clon de ddragon2)

Double Dragon II: The Revenge (US, bootleg)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 3 | 32768 | 5cc38bad | 8ebbb998cce48b5baa4a738c2d4c2e481e2637fb | maincpu | 8000 | good | - |
| 4 | 32768 | 78750947 | 6b8349c3cd27c37a4329cea213b6ff0167c4edee | maincpu | 10000 | good | - |
| 5 | 32768 | 49ddddcd | 91dc53718d04718b313f23d86e241027c89d1a03 | maincpu | 18000 | good | 26ab-0.bin |
| 6 | 32768 | 097eaf26 | 60504abd30fec44c45197cdf3832c87d05ef577d | maincpu | 20000 | good | - |
| 2 | 65536 | ea437867 | cd910203af0565f981b9bdef51ea6e9c33ee82d3 | sub | 0 | good | 26ae-0.bin |
| 11 | 32768 | 75e36cd6 | f24805f4f6925b3ac508e66a6fc25c275b05f3b9 | soundcpu | 0 | good | 26ad-0.bin |
| 1 | 65536 | 3ad1049c | 11d9544a56f8e6a84beb307a5c8a9ff8afc55c66 | chars | 0 | good | - |
| 27 | 65536 | fe42df5d | aab801346c2db04263cb61c97c6e086387675586 | sprites | 0 | good | - |
| 26 | 65536 | 42f582c6 | bb269f677321f706043aa33a12bd3ddda4c32e55 | sprites | 10000 | good | - |
| 23 | 65536 | e157319f | 8b898fa20329b12293e7cb7ffc2e1b17304f826f | sprites | 20000 | good | - |
| 22 | 65536 | 82e952c9 | d340262c11f3c0ef3640c487e6a78745a2fe97d4 | sprites | 30000 | good | - |
| 25 | 65536 | 4a4a085d | 80786c6fda135af1f9e9d8191879ab27baf36167 | sprites | 40000 | good | - |
| 24 | 65536 | c9d52536 | 54f9236c4d22e3fd79d66c3f45b134f1fc9a1d32 | sprites | 50000 | good | - |
| 21 | 65536 | 32ab0897 | f992dc3876621896b6e1fd6518f576b48d54a631 | sprites | 60000 | good | - |
| 20 | 65536 | a68e168f | 6ae596c097d7d435b767207012de1d23316d86d4 | sprites | 70000 | good | - |
| 17 | 65536 | 882f99b1 | 2fbb9171a2c9ddab177efe1e89e96426643d382b | sprites | 80000 | good | - |
| 16 | 65536 | e2fe3eca | bfd2e91261b9a002a99998486a2b606d4ee2e59b | sprites | 90000 | good | - |
| 18 | 65536 | 0e1c6c63 | 506e43161992c41d9b77c1df11228117f0587cbd | sprites | a0000 | good | - |
| 19 | 65536 | 0e21eae0 | 0cde9cdc6dbe2015e7f38b391c78cf3f16658e5c | sprites | b0000 | good | - |
| 15 | 65536 | 3c3f16f6 | 2fccbf1dd072c59b5923631fc1c6d40f7ea63996 | tiles | 0 | good | - |
| 13 | 65536 | 7c21be72 | 9935c983d0f7613ee192758ddcd8d8592e8bf78a | tiles | 10000 | good | - |
| 14 | 65536 | e92f91f4 | 4351b2b117c1104dcdb6f48531ddad385691c945 | tiles | 20000 | good | - |
| 12 | 65536 | 6896e2f7 | d230d2406ae451f59d1d0783b1d670a0d3e28d8c | tiles | 30000 | good | - |
| 7 | 65536 | 6d9e3f0f | 5c3e7fb2e46939dd3c540b9e1af9591dbfd15b19 | oki | 0 | good | - |
| 9 | 65536 | 0c15dec9 | b0a6bb13216f4321b5fc01a649ea84d2d1d51088 | oki | 10000 | good | - |
| 8 | 65536 | 151b22b4 | 3b0470df9b719dd76115d8c549010ec92e28d0d0 | oki | 20000 | good | - |
| 10 | 65536 | ae2fc028 | 94fea9088b7b412706b6aaf7aac856709649fb63 | oki | 30000 | good | - |
| 21j-k-0 | 256 | fdb130a9 | 4c4f214229b9fab2b5d69c745ec5428787b89e1f | proms | 0 | baddump | 21j-k-0 |
| prom.16 | 512 | 46339529 | 64f4c42a826d67b7cbaa8a23a45ebc4eb6248891 | proms | 100 | good | prom.16 |

### ddragon2j (clon de ddragon2)

Double Dragon II: The Revenge (Japan)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 26a9-0_j.ic38 | 32768 | 5e4fcdff | 78bf79a0b4f248c3355fef40448c76eb028f9163 | maincpu | 8000 | good | - |
| 26aa-0_j.ic52 | 32768 | bfb4ee04 | 3692bbdef7d5b7cc3eb76362945b91b4a0f6ad4b | maincpu | 10000 | good | - |
| 26ab-0.ic53 | 32768 | 49ddddcd | 91dc53718d04718b313f23d86e241027c89d1a03 | maincpu | 18000 | good | 26ab-0.bin |
| 26ac-0_j.ic63 | 32768 | 165858c7 | a00953df924cff9e79d28061849070f5401014d7 | maincpu | 20000 | good | - |
| 26ae-0.ic37 | 65536 | ea437867 | cd910203af0565f981b9bdef51ea6e9c33ee82d3 | sub | 0 | good | 26ae-0.bin |
| 26ad-0.ic41 | 32768 | 3788af3b | 7f8833b01522553c767c470a9c27d24e638f37b9 | soundcpu | 0 | good | - |
| 26a8-0e.19 | 65536 | 4e80cd36 | dcae0709f27f32effb359f6b943f61b102749f2a | chars | 0 | good | 26a8-0e.19 |
| 26j0-0.bin | 131072 | db309c84 | ee095e4a3bc86737539784945decb1f63da47b9b | sprites | 0 | good | 26j0-0.bin |
| 26j1-0.bin | 131072 | c3081e0c | c4a9ae151aae21073a2c79c5ac088c72d4f3d9db | sprites | 20000 | good | 26j1-0.bin |
| 26af-0.bin | 131072 | 3a615aad | ec90a35224a177d00327de6fd1a299df38abd790 | sprites | 40000 | good | 26af-0.bin |
| 26j2-0.bin | 131072 | 589564ae | 1e6e0ef623545615e8409b6d3ba586a71e2612b6 | sprites | 60000 | good | 26j2-0.bin |
| 26j3-0.bin | 131072 | daf040d6 | ab0fd5482625dbe64f0f0b0baff5dcde05309b81 | sprites | 80000 | good | 26j3-0.bin |
| 26a10-0.bin | 131072 | 6d16d889 | 3bc62b3e7f4ddc3200a9cf8469239662da80c854 | sprites | a0000 | good | 26a10-0.bin |
| 26j4-0.bin | 131072 | a8c93e76 | 54d64f052971e7fa0d21c5ce12f87b0fa2b648d6 | tiles | 0 | good | 26j4-0.bin |
| 26j5-0.bin | 131072 | ee555237 | f9698f3e57f933a43e508f60667c860dee034d05 | tiles | 20000 | good | 26j5-0.bin |
| 26j6-0.bin | 131072 | a84b2a29 | 9cb529e4939c16a0a42f45dd5547c76c2f86f07b | oki | 0 | good | 26j6-0.bin |
| 26j7-0.bin | 131072 | bc6a48d5 | 04c434f8cd42a8f82a263548183569396f9b684d | oki | 20000 | good | 26j7-0.bin |
| 21j-k-0 | 256 | fdb130a9 | 4c4f214229b9fab2b5d69c745ec5428787b89e1f | proms | 0 | baddump | 21j-k-0 |
| prom.16 | 512 | 46339529 | 64f4c42a826d67b7cbaa8a23a45ebc4eb6248891 | proms | 100 | good | prom.16 |

### ddragon2u (clon de ddragon2)

Double Dragon II: The Revenge (US)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| 26a9-04.bin | 32768 | f2cfc649 | d3f1e0bae02472914a940222e4f600170a91736d | maincpu | 8000 | good | 26a9-04.bin |
| 26aa-03.bin | 32768 | 44dd5d4b | 427c4e419668b41545928cfc96435c010ecdc88b | maincpu | 10000 | good | 26aa-03.bin |
| 26ab-0.bin | 32768 | 49ddddcd | 91dc53718d04718b313f23d86e241027c89d1a03 | maincpu | 18000 | good | 26ab-0.bin |
| 26ac-02.bin | 32768 | 097eaf26 | 60504abd30fec44c45197cdf3832c87d05ef577d | maincpu | 20000 | good | - |
| 26ae-0.bin | 65536 | ea437867 | cd910203af0565f981b9bdef51ea6e9c33ee82d3 | sub | 0 | good | 26ae-0.bin |
| 26ad-0.bin | 32768 | 75e36cd6 | f24805f4f6925b3ac508e66a6fc25c275b05f3b9 | soundcpu | 0 | good | 26ad-0.bin |
| 26a8-0.bin | 65536 | 3ad1049c | 11d9544a56f8e6a84beb307a5c8a9ff8afc55c66 | chars | 0 | good | - |
| 26j0-0.bin | 131072 | db309c84 | ee095e4a3bc86737539784945decb1f63da47b9b | sprites | 0 | good | 26j0-0.bin |
| 26j1-0.bin | 131072 | c3081e0c | c4a9ae151aae21073a2c79c5ac088c72d4f3d9db | sprites | 20000 | good | 26j1-0.bin |
| 26af-0.bin | 131072 | 3a615aad | ec90a35224a177d00327de6fd1a299df38abd790 | sprites | 40000 | good | 26af-0.bin |
| 26j2-0.bin | 131072 | 589564ae | 1e6e0ef623545615e8409b6d3ba586a71e2612b6 | sprites | 60000 | good | 26j2-0.bin |
| 26j3-0.bin | 131072 | daf040d6 | ab0fd5482625dbe64f0f0b0baff5dcde05309b81 | sprites | 80000 | good | 26j3-0.bin |
| 26a10-0.bin | 131072 | 6d16d889 | 3bc62b3e7f4ddc3200a9cf8469239662da80c854 | sprites | a0000 | good | 26a10-0.bin |
| 26j4-0.bin | 131072 | a8c93e76 | 54d64f052971e7fa0d21c5ce12f87b0fa2b648d6 | tiles | 0 | good | 26j4-0.bin |
| 26j5-0.bin | 131072 | ee555237 | f9698f3e57f933a43e508f60667c860dee034d05 | tiles | 20000 | good | 26j5-0.bin |
| 26j6-0.bin | 131072 | a84b2a29 | 9cb529e4939c16a0a42f45dd5547c76c2f86f07b | oki | 0 | good | 26j6-0.bin |
| 26j7-0.bin | 131072 | bc6a48d5 | 04c434f8cd42a8f82a263548183569396f9b684d | oki | 20000 | good | 26j7-0.bin |
| 21j-k-0 | 256 | fdb130a9 | 4c4f214229b9fab2b5d69c745ec5428787b89e1f | proms | 0 | baddump | 21j-k-0 |
| prom.16 | 512 | 46339529 | 64f4c42a826d67b7cbaa8a23a45ebc4eb6248891 | proms | 100 | good | prom.16 |

## CPU principal

- Modelo según MAME: Hitachi HD6309E (`maincpu`).
- Reloj del dispositivo en MAME: 3000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 3 000 000 Hz, los que da MAME: 192 ciclos por línea y 52 224 por cuadro. La E no divide el reloj.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones), en `placas/technos-ddragon/src/dd_bus.c`. Es el de Double Dragon salvo la RAM, que mide
  6 KB, y la paleta, que está detrás de los puertos:

  | Direcciones | Qué hay |
  |---|---|
  | 0x0000-0x17FF | RAM de trabajo, 6 KB |
  | 0x1800-0x1FFF | La capa de texto, de 8x8 |
  | 0x2000-0x27FF | RAM común con la segunda CPU: sus primeros 512 bytes, cuatro veces. Con ella en marcha se lee 0xFF y no se escribe |
  | 0x2800-0x2FFF | Sprites |
  | 0x3000-0x37FF | El fondo, de 16x16 |
  | 0x3800-0x380F | Los puertos |
  | 0x3C00-0x3DFF | Paleta: verde y rojo |
  | 0x3E00-0x3FFF | Paleta: azul |
  | 0x4000-0x7FFF | ROM con banco (0x3808): 8 bancos de 16 KB |
  | 0x8000-0xFFFF | ROM fija |

- Los puertos (0x3800-0x380F) son los de [Double Dragon](../ddragon/ficha.md), con los mismos bits.
- Vector y nivel de la IRQ de vídeo: la NMI (vector 0xFFFC, nivel 3 del chasis), al empezar el vblank. La FIRQ (0xFFF6, nivel 2) llega cada 16
  líneas, y la IRQ (0xFFF8, nivel 1) la pide la segunda CPU al terminar de mover los sprites. Las tres siguen puestas hasta que el juego las suelta.
- **La segunda CPU** (Z80, 4 MHz), en `src/ddragon2_segunda.c`:

  | Direcciones | Qué hay |
  |---|---|
  | 0x0000-0xBFFF | ROM |
  | 0xC000-0xC3FF | RAM, 1 KB. La principal solo ve la primera mitad |
  | 0xD000 | Escritura: suelta su NMI, la que pide la principal con 0x380F |
  | 0xE000 | Escritura: pide la IRQ de la principal |

- **El tiempo de las tres CPU** es el de Double Dragon: los tramos de MAME (`placas/comun/src/reparto.h`). Aquí la principal y los dos Z80 se esperan
  más, y en qué ciclo se para cada una se nota: se midió con este juego y está en la `PROCEDENCIA.md` de `nucleos/m6809` y de `nucleos/z80_placa`.

## CPU de sonido y chips

- Zilog Z80 (`sub`, cpu): 4000000 Hz.
- Zilog Z80 (`soundcpu`, cpu): 3579545 Hz.
- YM2151 OPM (`fmsnd`, audio): 3579545 Hz.
- OKI MSM6295 ADPCM (`oki`, audio): 1056000 Hz.
- Dispositivos según MAME: `hd6309e`, `timer`, `z80`, `z80`, `generic_latch_8`, `ym2151`, `okim6295`.
- Mapa de memoria de la CPU de sonido y de los chips, en `src/ddragon2_sonido.c`:

  | Direcciones | Qué hay |
  |---|---|
  | 0x0000-0x7FFF | ROM |
  | 0x8000-0x87FF | RAM, 2 KB |
  | 0x8800-0x8801 | YM2151. Sus temporizadores piden la INT |
  | 0x9800 | MSM6295 |
  | 0xA000 | Lectura: lo que mandó la principal, que llega con la NMI. Leerlo la suelta |

- El MSM6295 da una muestra cada 132 ciclos de los suyos: 8000 Hz.
- La mezcla, medida contra el audio de MAME: el YM2151 con ganancia 0,35 y el MSM6295 con 0,20, en mono.

## Vídeo

- Pantalla `screen`: raster, 256x240 visibles, rotación 0, 57.444853 Hz.
- Reloj de píxel 6000000 Hz; total 384x272; horizontal visible 0 a 256, vertical visible 0 a 240.
- Línea en la que se pide la IRQ de vídeo: la NMI, en la 240; la FIRQ, en la 16, 32, 48... 240, y en la 264.
- Las IRQ y el perro guardián, como los escribe `ddragon2run --describir`:
- IRQ de nivel 1, que pide un chip de la placa.
- IRQ de nivel 2, que pide un chip de la placa.
- IRQ de nivel 3, que pide un chip de la placa.
- Sin perro guardián.
- Los códigos de sprite tienen un bit más que en Double Dragon, y su color, uno menos.

## Almacenamiento

- Sin EEPROM ni NVRAM según MAME.
- Imagen de fábrica: ninguna. La placa no guarda nada al apagarse.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `ddragon2`, `ddragon2bl`, `ddragon2j`, `ddragon2u`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW0 | 07 | Coin A | 00 4 Coins/1 Credit; 01 3 Coins/1 Credit; 02 2 Coins/1 Credit; 07* 1 Coin/1 Credit; 06 1 Coin/2 Credits; 05 1 Coin/3 Credits; 04 1 Coin/4 Credits; 03 1 Coin/5 Credits | - |
  | DSW0 | 38 | Coin B | 00 4 Coins/1 Credit; 08 3 Coins/1 Credit; 10 2 Coins/1 Credit; 38* 1 Coin/1 Credit; 30 1 Coin/2 Credits; 28 1 Coin/3 Credits; 20 1 Coin/4 Credits; 18 1 Coin/5 Credits | - |
  | DSW0 | 40 | Cabinet | 40* Upright; 00 Cocktail | - |
  | DSW0 | 80 | Flip Screen | 80* Off; 00 On | - |
  | DSW1 | 03 | Difficulty | 01 Easy; 03 Medium; 02* Hard; 00 Hardest | - |
  | DSW1 | 04 | Demo Sounds | 00 Off; 04* On | - |
  | DSW1 | 08 | Hurricane Kick | 00* Easy; 08 Normal | - |
  | DSW1 | 30 | Timer | 00 Very Fast; 10* Fast; 30 Normal; 20 Slow | - |
  | DSW1 | C0 | Lives | C0 1; 80* 2; 40 3; 00 4 | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: no.
- Control `joy`, 8 vías, 3 botones: jugadores 1, 2.
- Entrada de prueba del oráculo: la misma en `mame/entrada.lua` y en `ddragon2run`, por fotograma. Moneda 1 en los fotogramas 300-302 de cada 500,
  Start 1 en los 330-332, y el mando 1 con un control distinto cada 40 fotogramas, los 8 primeros: `((k / 40) * 7 + semilla) mod 7` (derecha,
  izquierda, arriba, abajo y los tres botones).
- **Los botones:** el 1 pega hacia la izquierda, el 2 salta y el 3 pega hacia la derecha. De frente es un puñetazo y de espaldas, una patada.
- **La partida (G6):** `ddragon2run --avanzar --jugadores 2` y, en MAME, `MAME_ENTRADA=avanzar` y `MAME_JUGADORES=2`. De cada 240 fotogramas, cada
  jugador camina 200 a la derecha y 40 a la izquierda; sube los primeros 10 y baja los 60 siguientes, para rodear los helicópteros. Pega 4 fotogramas
  de cada 8, y cada 120 cambia entre el botón 1 y el 3. El segundo va 12 fotogramas detrás, y los dos meten otra moneda y pulsan Start cada 600.
  Vencen al jefe y pasan al segundo nivel entre los fotogramas 18 000 y 18 250.
- **Accesos donde no hay nada,** en 30 000 fotogramas de esa partida: 467 de la CPU principal en `ddragon2` y `ddragon2u`, 58 en `ddragon2bl` y 124 en
  `ddragon2j` (en 0x3A00-0x3A03), y 647 de la segunda en los dos primeros y 562 en `ddragon2bl` (en 0xF9xx). Son del programa: en MAME la partida sale
  igual.
- **Partida larga** (2026-12-26): con esa misma entrada, 30 000 fotogramas de cada uno de los 4 sets, casi 9 minutos, son los de MAME en memoria, sucesos
  y audio.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la NMI (vector 0xFFFC), una por vblank. La primera cae en el fotograma 1.
- Punto de muestra: con el contexto ya apilado, antes de la primera instrucción del manejador. En MAME, la lectura del vector; en `ddragon2run`, al
  atenderla (`m6809_int_ack`). Las otras dos CPU van entonces por donde terminó el tramo anterior, igual que en MAME.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 0000 1800
- paleta main 3C00 400
- texto main 1800 800
- sprites main 2800 800
- fondo main 3000 800
- comun sub C000 400
- ram_audio audio 8000 800

Sin pila: no aplica porque la RAM entera de las tres CPU sale igual que en MAME en cada cuadro, con sus pilas.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Hitachi HD6309E) | Código propio, [`nucleos/m6809`](../../nucleos/m6809/PROCEDENCIA.md): corre en modo emulación, que es un MC6809, como en Double Dragon | MIT (este repo) | MAME 0.289 como referencia |
| Recompilador del 6809 | Código propio, `nucleos/m6809_gen`, con el recorrido que comparte con `nucleos/konami_gen` | MIT (este repo) | Este repo |
| Zilog Z80 (los dos) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) de este repo, con los tramos de [`nucleos/z80_placa`](../../nucleos/z80_placa/PROCEDENCIA.md) | MIT | La de su `PROCEDENCIA.md` |
| YM2151 OPM | [`nucleos/ym2151`](../../nucleos/ym2151/PROCEDENCIA.md) de este repo, port a C de ymfm | BSD-3-Clause | La de su `PROCEDENCIA.md` |
| OKI MSM6295 ADPCM | [`nucleos/okim6295`](../../nucleos/okim6295/PROCEDENCIA.md) de este repo, port a C de `okim6295.cpp` de MAME | BSD-3-Clause | MAME 0.289 |
| Mezcla del audio | [`nucleos/remuestreo`](../../nucleos/remuestreo/PROCEDENCIA.md) de este repo, port a C del remuestreador de MAME | BSD-3-Clause | MAME 0.289 |
| Chips de vídeo y de E/S | Código propio, en `placas/technos-ddragon`: la placa la comparte con Double Dragon | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |
