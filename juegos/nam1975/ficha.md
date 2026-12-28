# Ficha: nam1975

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

nam1975

## Sets

Padre: nam1975 — NAM-1975 (NGM-001 ~ NGH-001) (1990, SNK).
Driver en MAME: `snk/neogeo.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| nam1975 | - | 1990 | SNK | 2 | 4 | NAM-1975 (NGM-001 ~ NGH-001) |

### nam1975 (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| neogeo/sp-s2.sp1 | 131072 | 9036d879 | 4f5ed7105b7128794654ce82b51723e16e389543 | mainbios | 0 | good | - |
| 001-p1.p1 | 524288 | cc9fc951 | 92f4e6ddeeb825077d92dbb70b50afea985f15c0 | cslot1:maincpu | 0 | good | - |
| 001-s1.s1 | 131072 | 7988ba51 | bc2f661f381b06b34ac2fa215dd5689d3bf84832 | cslot1:fixed | 0 | good | - |
| neogeo/sfix.sfix | 131072 | c2ea0cfd | fd4a618cdcdbf849374f0a50dd8efe9dbab706c3 | fixedbios | 0 | good | - |
| neogeo/000-lo.lo | 131072 | 5a86cff2 | 5992277debadeb64d1c1c64b0a92d9293eaf7e4a | spritegen:zoomy | 0 | good | - |
| neogeo/sm1.sm1 | 131072 | 94416d67 | 42f9d7ddd6c0931fd64226a60dc73602b2819dcf | audiobios | 0 | good | - |
| 001-m1.m1 | 262144 | ba874463 | a83514f4b20301f84a98699900e2593f1c1b8846 | cslot1:audiocpu | 0 | good | - |
| 001-v11.v11 | 524288 | a7c3d5e5 | e3efc86940f91c53b7724c4566cfc21ea1a7a465 | cslot1:ymsnd:adpcma | 0 | good | - |
| 001-v21.v21 | 524288 | 55e670b3 | a047049646a90b6db2d1882264df9256aa5a85e5 | cslot1:ymsnd:adpcmb | 0 | good | - |
| 001-v22.v22 | 524288 | ab0d8368 | 404114db9f3295929080b87a5d0106b40da6223a | cslot1:ymsnd:adpcmb | 80000 | good | - |
| 001-v23.v23 | 524288 | df468e28 | 4e5d4a709a4737a87bba4083aeb788f657862f1a | cslot1:ymsnd:adpcmb | 100000 | good | - |
| 001-c1.c1 | 524288 | 32ea98e1 | c2fb3fb7dd14523a4b4b7fbdb81f44cb4cc48239 | cslot1:sprites | 0 | good | - |
| 001-c2.c2 | 524288 | cbc4064c | 224c970fd060d841fd430c946ef609bb57b6d78c | cslot1:sprites | 1 | good | - |
| 001-c3.c3 | 524288 | 0151054c | f24fb501a7845f64833f4e5a461bcf9dc3262557 | cslot1:sprites | 100000 | good | - |
| 001-c4.c4 | 524288 | 0a32570d | f108446ec7844fde25f7a4ab454f76d384bf5e52 | cslot1:sprites | 100001 | good | - |
| 001-c5.c5 | 524288 | 90b74cc2 | 89898da36db259180e5261ed45eafc99ca13e504 | cslot1:sprites | 200000 | good | - |
| 001-c6.c6 | 524288 | e62bed58 | d05b2903b212a51ee131e52c761b714cb787683e | cslot1:sprites | 200001 | good | - |

## CPU principal

- Modelo según MAME: Motorola MC68000 (`maincpu`).
- Reloj del dispositivo en MAME: 12000000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: 12 MHz (la mitad del cristal de 24 MHz).
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): leído en `snk/neogeo.cpp`, `neogeo.h` y `neogeo_v.cpp` de MAME 0.289 (BSD-3, como referencia de comportamiento). El juego usa la máquina `neobase` (MVS de un cartucho, mandos en el borde, tarjeta de memoria sin insertar).

  | Direcciones | Qué es |
  |---|---|
  | 0x000000-0x00007F | Vectores: los de la BIOS o los del cartucho, según el bit 1 del latch de sistema |
  | 0x000080-0x0FFFFF | ROM P del cartucho (512 KB con los bytes cambiados y ceros hasta 1 MB, medido) |
  | 0x100000-0x10FFFF | RAM de trabajo, 64 KB, con espejos hasta 0x1FFFFF |
  | 0x200000-0x2FFFFF | Banco del cartucho; con 1 MB o menos queda en el principio de la ROM. Escribir en 0x2FFFF0 cambia de banco |
  | 0x300000 | Lectura: P1 (byte alto) y DIP (bajo). Escritura en 0x300001: perro guardián |
  | 0x300080 | Lectura: servicio y sentido JAMMA (0xFF80 en reposo) |
  | 0x320000 | Escritura del byte alto: latch hacia el Z80. Lectura: respuesta del Z80 (byte alto); monedas, servicio, TP y DOUT del reloj (byte bajo) |
  | 0x340000 | Lectura: P2 (byte alto) |
  | 0x380000 | Lectura: start y select (bits 8-11), tarjeta (12-14, 0x7 sin ella), MVS (15). Escritura del byte bajo: control de E/S (0x380051: reloj uPD4990A; bit 0 dato, bit 1 reloj, bit 2 STB) |
  | 0x3A0000-0x3A001F | Escritura del byte bajo: latch HC259. La salida es (dirección >> 1) & 7 y el valor el bit 4: 0 sombra, 1 vectores del cartucho, 5 audio y fija del cartucho, 6 SRAM escribible, 7 banco de paleta |
  | 0x3C0000-0x3C000F | Vídeo: dirección, dato y módulo de la VRAM, control y contador de línea, contador de la IRQ de posición (0x3C0008 y 0x3C000A), reconocimiento de IRQ (0x3C000C) |
  | 0x400000-0x401FFF | Paleta, 4096 palabras por banco, con espejos hasta 0x7FFFFF |
  | 0x800000-0xBFFFFF | Tarjeta de memoria: sin ella lee 0xFFFF, con 2 ciclos de espera |
  | 0xC00000-0xC1FFFF | BIOS, con espejos hasta 0xCFFFFF |
  | 0xD00000-0xD0FFFF | SRAM de respaldo, 64 KB, con espejos hasta 0xDFFFFF; solo se escribe con el bit 6 del latch |
  | Lo demás | Bus abierto: devuelve la palabra que hay en el PC |

- Vector y nivel de la IRQ de vídeo: nivel 1 (vector en 0x64) en el vblank, nivel 2 (0x68) del temporizador de posición y nivel 3 (0x6C) pendiente al arrancar en frío; las tres se reconocen escribiendo en 0x3C000C (bit 2 = nivel 1, bit 1 = nivel 2, bit 0 = nivel 3).
- **BIOS:** el 68000 arranca en ella y también se recompila. La que usa MAME 0.289 de fábrica es `sp-s2.sp1` (MVS Europa), comprobada contra su región `mainbios` byte a byte.

## CPU de sonido y chips

- Zilog Z80 (`audiocpu`, cpu): 4000000 Hz.
- YM2610 OPNB (`ymsnd`, audio): 8000000 Hz.
- Dispositivos según MAME: `m68000`, `z80`, `hc259`, `neosprite_opt`, `ipt_merge_all_hi`, `generic_latch_8`, `generic_latch_8`, `ym2610`, `upd4990a`, `nvram`, `ng_memcard`, `neogeo_ctrl_edge`, `neogeo_joyac`, `neogeo_control_port`, `neogeo_control_port`, `neogeo_cart_slot`, `neocart_rom`.
- Mapa de memoria de la CPU de sonido y de los chips (leído en `neogeo.cpp`):

  | Del Z80 | Qué es |
  |---|---|
  | 0x0000-0x7FFF | ROM fija: `sm1.sm1` (BIOS) o `001-m1.m1`, según el bit 5 del latch |
  | 0x8000, 0xC000, 0xE000, 0xF000 | Ventanas de 16, 8, 4 y 2 KB sobre la M1. Arrancan en los bancos 0x02, 0x06, 0x0E y 0x1E |
  | 0xF800-0xFFFF | RAM, 2 KB |
  | Puerto 0x00 | Latch del 68000: leer; escribir lo da por atendido |
  | Puertos 0x04-0x07 | YM2610 |
  | Puertos 0x08 y 0x18 (escritura) | Activa y desactiva la NMI, que pide el latch pendiente |
  | Puertos 0x08-0x0B (lectura) | Cambia el banco de 0xF000, 0xE000, 0xC000 u 0x8000; el número son los bits 8-15 de la dirección |
  | Puerto 0x0C (escritura) | Respuesta hacia el 68000 |

  La IRQ del Z80 la pide el YM2610. Salida estéreo: el SSG a los dos lados con ganancia 0,84 y FM más ADPCM, cada canal en su lado, con 0,98.

## Vídeo

- Pantalla `screen`: raster, 320x224 visibles, rotación 0, 59.185606 Hz.
- Reloj de píxel 6000000 Hz; total 384x264; horizontal visible 28 a 348, vertical visible 16 a 240.
- Línea en la que se pide la IRQ de vídeo: la 240, 58 ciclos del cristal (29 del 68000) después de empezar. La de posición sale de un contador en ciclos de píxel que el programa carga. Se miden contra MAME en G2.
- Las IRQ y el perro guardián, como los escribe `nam1975run --describir` (nivel 1, vblank; nivel 2, posición; nivel 3, encendido):
- IRQ de nivel 1, que pide un chip de la placa.
- IRQ de nivel 2, que pide un chip de la placa.
- IRQ de nivel 3, que pide un chip de la placa.
- Perro guardián de 0.135168 s.

  El plazo del perro guardián es el de MAME: 3 244 030 ciclos del cristal.

## Almacenamiento

- Según MAME: `nvram`.
- Imagen de fábrica: ninguna. La SRAM de respaldo nace en ceros y la BIOS la prepara al arrancar. La tarjeta de memoria no está insertada.
- Reloj de tiempo real uPD4990A (32768 Hz). MAME lo pone con la hora del anfitrión; para comparar se arranca con `-playback` de un `.inp` sin cuadros, que fija la hora de arranque, y el recompilado usa la misma (2026-01-01 12:00:00, medido: avanza con el tiempo emulado).
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `nam1975`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW | 01 | Setting Mode | 01* Off; 00 On | - |
  | DSW | 02 | Cabinet | 02* Normal; 00 VS Mode | - |
  | DSW | 04 | Controller | 04* Joystick; 00 Mahjong Panel | - |
  | DSW | 18 | COMM Setting (Cabinet No.) | 18* 1; 10 2; 08 3; 00 4 | - |
  | DSW | 20 | COMM Setting (Link Enable) | 20* Off; 00 On | - |
  | DSW | 40 | Free Play | 40* Off; 00 On | - |
  | DSW | 80 | Freeze | 80* Off; 00 On | - |

## Entradas

- Jugadores: 2; monedas: 2; servicio: sí.
- Control `joy`, 8 vías, 4 botones: jugadores 1, 2.
- Entrada de prueba del oráculo: la misma en `placas/neogeo/mame/entrada.lua` y en `nam1975run`, por fotograma. Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y el mando 1 con un control distinto cada 40 fotogramas, los 8 primeros: `((k / 40) * 7 + semilla) mod 8` (arriba, abajo, izquierda, derecha, A, B, C y D), con k el fotograma y semilla 1.
- Puertos (activos bajos): 0x300000 byte alto = P1 (arriba, abajo, izquierda, derecha, A, B, C, D en los bits 8-15), 0x340000 igual con P2, 0x380000 bits 8 y 10 = start 1 y 2, 0x320001 bits 0-2 = monedas 1 y 2 y servicio.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vblank, nivel 1 (autovector 25, vector en 0x64). El vector lo pone la BIOS (0xC00438) o el cartucho (0x000918) según el bit 1 del latch de sistema. Los fotogramas en los que no se atiende no cuentan.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, cuando el 68000 lee el vector; en `nam1975run`, al terminar la entrada a la interrupción.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- ram main 100000 10000
- vram video 0000 11000
- pal main 400000 2000
- zram audio f800 800
- ram_baja_sin_pila main 100000 f200
- ram_alta_sin_pila main 10f300 d00

La VRAM son las 0x8800 palabras del chip de sprites, que no están en el mapa de ninguna CPU (MAME la guarda en `:spritegen`). La paleta es el banco a la vista.

El 68000 corre siempre en modo supervisor, con una sola pila que nace en 0x10F300 (el SSP inicial de la BIOS y del cartucho). Medido en MAME en 6000 fotogramas con la entrada de prueba, no bajó de 0x10F282; se deja fuera 0x10F200-0x10F2FF. Encima de la pila quedan las variables de la BIOS.

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Motorola MC68000) | `nucleos/m68k` (copia del de `Xalcker/retrorecomp`; ver su `PROCEDENCIA.md`) | MIT | retrorecomp `5ba5ae2` |
| Zilog Z80 | `nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios; corre por tramos con `nucleos/z80_placa` | MIT | la de su `PROCEDENCIA.md` |
| YM2610 OPNB | `nucleos/ym2610`: registros, temporizadores, IRQ e indicadores como ymfm de Aaron Giles; el sonido está pendiente (G5) | BSD-3-Clause | MAME 0.289 (ymfm) |
| Reloj uPD4990A | `nucleos/upd4990a`: port a C de `upd1990a.cpp` de MAME (ver su `PROCEDENCIA.md`) | BSD-3-Clause (la de MAME) | MAME 0.289 |
| Vídeo (LSPC: sprites, capa fija y paleta) | `placas/neogeo/src/neogeo_video.c`: port a C de `neogeo_spr.cpp` y `neogeo_v.cpp` de MAME | BSD-3-Clause (la de MAME) | MAME 0.289 |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/neogeo/src/neogeo_load.c`; sin EEPROM, la SRAM de respaldo nace en ceros | MIT | este repo |
| Mapa, E/S, IRQ, sonido de la placa y volcado | `placas/neogeo/src/`, con `neogeo.cpp` de MAME 0.289 como referencia de comportamiento | MIT | este repo |
| Reparto del tiempo entre las CPU | `placas/comun/src/reparto.c` | MIT | este repo |
| Recompilador del 68000 (cartucho y BIOS) | `nucleos/m68k_gen` (ver su `PROCEDENCIA.md`) y `placas/neogeo/tools/neogeorecomp.c` | MIT | este repo |
| Momento en que se atiende la IRQ | `nucleos/m68k_irq` (ver su `PROCEDENCIA.md`): datos del microcódigo del 68000 de MAME | BSD-3-Clause (la de MAME) | MAME 0.289 |
