# Ficha: pengo

Datos de MAME 0.289 (mame0289) (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. Lo marcado con POR COMPLETAR se rellena a mano; `tools/alta/validar_juego.py` dice qué falta.

## id

pengo

## Sets

Padre: pengo — Pengo (World, not encrypted, rev A) (1982, Sega).
Driver en MAME: `pacman/pengo.cpp` (estado `good`).

| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |
|---|---|---|---|---|---|---|
| pengo | - | 1982 | Sega | 2 | 1 | Pengo (World, not encrypted, rev A) |
| pengoj | pengo | 1982 | Sega | 2 | 1 | Pengo (Japan, not encrypted) |

**Los que quedan fuera (2026-12-25).** El driver de MAME tiene más clones con este mismo hardware. En `pengojb`, `pengojbl` y `penta`, lo que
el Z80 lee al buscar una instrucción no es lo que lee como dato en la misma dirección: MAME los separa en un espacio `opcodes` aparte
(medido comparando los dos espacios de cada set). `nucleos/z80`, su recompilador y el mapa del bus solo tienen un programa, así que hoy no
caben. `pengo` y `pengoj` no están cifrados: ahí ese espacio no existe.

### pengo (padre)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| epr-5128.ic8 | 4096 | 3dfeb20e | a387b72501da77bf38b58619d2099083a0463e1f | maincpu | 0 | good | - |
| epr-5129.ic7 | 4096 | 1db341bd | d1c66bb9cf479e6960dbcd35c820097a81eaa555 | maincpu | 1000 | good | - |
| epr-5130.ic15 | 4096 | 7c2842d5 | a8a568da68babd0ccb9f2cee4182fc01c3138494 | maincpu | 2000 | good | - |
| epr-5131a.ic14 | 4096 | 6e3c1f2f | 2ee821b0f6e0f3cfeae7f5ff25a6e9bd977efce0 | maincpu | 3000 | good | - |
| epr-5132.ic21 | 4096 | 95f354ff | fdebc68a6d87f8ecdf52a57a34ae5ae844a13510 | maincpu | 4000 | good | - |
| epr-5133.ic20 | 4096 | 0fdb04b8 | ed814d58318c1055e475ff678609d189727bf9b4 | maincpu | 5000 | good | - |
| epr-5134.ic32 | 4096 | e5920728 | 0ac5ffdad7bdcb32e630b9582e1b1aaece5198c9 | maincpu | 6000 | good | - |
| epr-5135a.ic31 | 4096 | 13de47ed | 332b484d47c9921ed93432755bb2d7a9d4628939 | maincpu | 7000 | good | - |
| epr-1640.ic92 | 8192 | d7eec6cd | e542bcc28f292be9a0a29d949de726e0b55e654a | gfx1 | 0 | good | - |
| epr-1695.ic105 | 8192 | 5bfd26e9 | bdec535e486b43a8f5550334beff423eeace10b2 | gfx1 | 1000 | good | - |
| pr1633.ic78 | 32 | 3a5844ec | 680eab0e1204c9b74adc11588461651b474021bb | proms | 0 | good | - |
| pr1634.ic88 | 1024 | 766b139b | 3fcd66610fcaee814953a115bf5e04788923181f | proms | 20 | good | - |
| pr1635.ic51 | 256 | c29dea27 | 563c9770028fe39188e62630711589d6ed242a66 | namco | 0 | good | - |
| pr1636.ic70 | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | - |

### pengoj (clon de pengo)

Pengo (Japan, not encrypted)

| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |
|---|---|---|---|---|---|---|---|
| epr-5120.ic8 | 4096 | f01afb60 | 1db732a17a9f79f8f1751f80c77889142928e41b | maincpu | 0 | good | - |
| epr-5121.ic7 | 4096 | 2eb38353 | d351347f93a3ed01c8b5274ec19352dd611a8dd4 | maincpu | 1000 | good | - |
| epr-5122.ic15 | 4096 | c33400d7 | 7b9617d22a9de8d3658abe34b5d2171ce37acc39 | maincpu | 2000 | good | - |
| epr-5123.ic14 | 4096 | 6a85c6a2 | 444acc08607c892bb20b3a02753169addf5b11de | maincpu | 3000 | good | - |
| epr-5124.ic21 | 4096 | 95f354ff | fdebc68a6d87f8ecdf52a57a34ae5ae844a13510 | maincpu | 4000 | good | epr-5132.ic21 |
| epr-5125.ic20 | 4096 | 1a42310f | fef20385299a709ee17ed16510ac5702bd5cc257 | maincpu | 5000 | good | - |
| epr-5126.ic32 | 4096 | e5920728 | 0ac5ffdad7bdcb32e630b9582e1b1aaece5198c9 | maincpu | 6000 | good | epr-5134.ic32 |
| epr-5127.ic31 | 4096 | a7d3d1d6 | 20e4353208c3803d8879b25f821ea617e9a19cc4 | maincpu | 7000 | good | - |
| epr-1640.ic92 | 8192 | d7eec6cd | e542bcc28f292be9a0a29d949de726e0b55e654a | gfx1 | 0 | good | epr-1640.ic92 |
| epr-1695.ic105 | 8192 | 5bfd26e9 | bdec535e486b43a8f5550334beff423eeace10b2 | gfx1 | 1000 | good | epr-1695.ic105 |
| pr1633.ic78 | 32 | 3a5844ec | 680eab0e1204c9b74adc11588461651b474021bb | proms | 0 | good | pr1633.ic78 |
| pr1634.ic88 | 1024 | 766b139b | 3fcd66610fcaee814953a115bf5e04788923181f | proms | 20 | good | pr1634.ic88 |
| pr1635.ic51 | 256 | c29dea27 | 563c9770028fe39188e62630711589d6ed242a66 | namco | 0 | good | pr1635.ic51 |
| pr1636.ic70 | 256 | 77245b66 | 0c4d0bee858b97632411c440bea6948a74759746 | namco | 100 | good | pr1636.ic70 |

## CPU principal

- Modelo según MAME: Zilog Z80 (`maincpu`).
- Reloj del dispositivo en MAME: 3072000 Hz. Puede ser un múltiplo del reloj efectivo del bus.
- Reloj efectivo del bus: POR COMPLETAR.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): POR COMPLETAR.
- Vector y nivel de la IRQ de vídeo: POR COMPLETAR.

## CPU de sonido y chips

- Namco WSG (`namco`, audio): 96000 Hz.
- Dispositivos según MAME: `z80`, `ls259`, `namco_wsg`.
- Mapa de memoria de la CPU de sonido y de los chips: POR COMPLETAR.

## Vídeo

- Pantalla `screen`: raster, 288x224 visibles, rotación 90, 60.606061 Hz.
- Reloj de píxel 6144000 Hz; total 384x264; horizontal visible 0 a 288, vertical visible 0 a 224.
- Línea en la que se pide la IRQ de vídeo: POR COMPLETAR.
- Las IRQ y el perro guardián, una línea por cada uno, como los escribe `pengorun --describir`: POR COMPLETAR. «- IRQ de nivel 4 en la línea 240, hasta que la CPU la atiende.» (o «hasta que el juego la reconoce.») y «- Perro guardián de 3 s.» (o «de 16 cuadros.», o «- Sin perro guardián.»).

## Almacenamiento

- Sin EEPROM ni NVRAM según MAME.
- Imagen de fábrica: POR COMPLETAR (el set no trae ninguna).
- Interruptores DIP:
  - Bonus Life (por omisión: 30000)
  - Demo Sounds (por omisión: On)
  - Cabinet (por omisión: Upright)
  - Lives (por omisión: 3)
  - Rack Test (Cheat) (por omisión: Off)
  - Difficulty (por omisión: Medium)
  - Coin A (por omisión: 1 Coin/1 Credit)
  - Coin B (por omisión: 1 Coin/1 Credit)

## Entradas

- Jugadores: 2; monedas: 3; servicio: sí.
- Control `joy`, 4 vías, 1 botones: jugadores 1, 2.
- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): POR COMPLETAR.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: POR COMPLETAR.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): POR COMPLETAR.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- POR COMPLETAR

## Procedencia

| Componente | Origen | Licencia | Versión fijada |
|---|---|---|---|
| CPU principal (Zilog Z80) | [`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) de este repo | MIT (retrorecomp, mismo titular) | La de su `PROCEDENCIA.md` |
| Recompilador del Z80 | [`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md) de este repo | MIT (retrorecomp, mismo titular) | La de su `PROCEDENCIA.md` |
| Namco WSG | Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md) | MIT (este repo) | MAME 0.289 como referencia |
| Mezcla del audio | [`nucleos/remuestreo`](../../nucleos/remuestreo/PROCEDENCIA.md) de este repo, port a C del remuestreador de MAME | BSD-3-Clause | MAME 0.289 |
| Chips de vídeo y de E/S | Código propio: el circuito de Pac-Man, [`nucleos/pacman_video`](../../nucleos/pacman_video/PROCEDENCIA.md), y el mapa en `src/pengo_bus.c` | MIT (este repo) | MAME 0.289 como referencia |
| Cargador de sets y EEPROM | El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM | MIT (este repo) | Este repo |

**Búsqueda de código con licencia MIT (2026-12-25).** No hizo falta: la placa no lleva ningún chip que no esté ya en `nucleos/`. Todo lo
trajo Pac-Man, y su ficha dice qué se buscó.
