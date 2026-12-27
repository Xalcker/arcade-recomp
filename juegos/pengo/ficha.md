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
- Reloj efectivo del bus: 3.072 MHz (el cristal de 18.432 MHz entre 6), sin esperas.
- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones), medido en MAME 0.289 con scripts de Lua; el código de MAME no se copia. No hay
  espejos: fuera de estas zonas se lee 0 y escribir no hace nada.

  | Direcciones | Lectura | Escritura |
  |---|---|---|
  | 0x0000-0x7FFF | ROM, 32 KB | nada |
  | 0x8000-0x83FF | RAM de vídeo: la loseta | la misma |
  | 0x8400-0x87FF | RAM de color: la paleta de la loseta | la misma |
  | 0x8800-0x8FEF | RAM de trabajo | la misma |
  | 0x8FF0-0x8FFF | RAM de los 8 sprites (forma y paleta) | la misma |
  | 0x9000-0x901F | `DSW2` | registros del WSG (4 bits), uno por dirección |
  | 0x9020-0x902F | `DSW2` | posición X e Y de los 8 sprites |
  | 0x9030-0x903F | `DSW2` | nada |
  | 0x9040-0x9047 | `DSW1` | latch LS259, un bit por dirección: 0 IRQ, 1 sonido, 2 mitad de los colores, 3 volteo, 4 y 5 contadores de monedas, 6 mitad de las paletas, 7 mitad de los gráficos |
  | 0x9070 | `DSW1` | perro guardián |
  | 0x9048-0x906F y 0x9071-0x907F | `DSW1` | nada |
  | 0x9080-0x90BF | `IN1` | nada |
  | 0x90C0-0x90FF | `IN0` | nada |

  Tampoco hay puertos de `IN` y `OUT`.
- Vector y nivel de la IRQ de vídeo: la única línea INT del Z80, en IM 1: la rutina está en 0x0038.
- **Al encender y al reiniciar:** como en Pac-Man (su [ficha](../puckman/ficha.md) dice los registros). Las memorias no cambian con un
  reinicio y el latch queda en 0.

## CPU de sonido y chips

- Namco WSG (`namco`, audio): 96000 Hz.
- Dispositivos según MAME: `z80`, `ls259`, `namco_wsg`.
- Mapa de memoria de la CPU de sonido y de los chips: no hay CPU de sonido. Los registros del WSG están en 0x9000-0x901F del Z80 y el bit
  1 del latch enciende el sonido. Lo que hace cada registro está en [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md).
- **La salida (G5)** es mono y se mezcla como en Pac-Man (`nucleos/namco_wsg/wsg_salida.c`).

## Vídeo

- Pantalla `screen`: raster, 288x224 visibles, rotación 90, 60.606061 Hz.
- Reloj de píxel 6144000 Hz; total 384x264; horizontal visible 0 a 288, vertical visible 0 a 224.
- IRQ de nivel 1 en la línea 224, hasta que el juego la reconoce.
- Perro guardián de 16 cuadros.
- Línea en la que se pide la IRQ de vídeo: la 224, al empezar el vblank (la primera, un cuadro después de encender). Medido en MAME 0.289 con
  programas propios en lugar de la ROM: se pide solo si el bit 0 del latch está en 1 en ese momento, y sigue pedida hasta que el juego lo
  pone en 0. El perro guardián cuenta vblanks y reinicia en el 16.º sin tocarlo; solo cuenta escribir en 0x9070.
- **La imagen (G4)** es la del circuito de Pac-Man ([`nucleos/pacman_video`](../../nucleos/pacman_video/PROCEDENCIA.md)), con el doble de
  todo: 512 losetas, 128 sprites, 64 paletas y 32 colores, y un bit del latch para elegir cada mitad. Los tres primeros sprites no van
  corridos, como sí van en Pac-Man.

## Almacenamiento

- Sin EEPROM ni NVRAM según MAME.
- Imagen de fábrica: ninguna. El récord se pierde al apagar la máquina.
- De fábrica, `DSW1` = 0xB0 y `DSW2` = 0xCC en los dos sets. Los bits de `DSW1`, según MAME: 0 vida extra, 1 sonido en la demostración, 2
  tipo de mueble (1: de mesa), 3 y 4 vidas, 5 prueba de tableros (0: encendida), 6 y 7 dificultad. En `DSW2`, los cuatro bajos son las
  monedas de la ranura 1 y los altos, los de la 2.
- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):

  `pengo`, `pengoj`:

  | Banco | Máscara | Interruptor | Valores | Solo si |
  |---|---|---|---|---|
  | DSW1 | 01 | Bonus Life | 00* 30000; 01 50000 | - |
  | DSW1 | 02 | Demo Sounds | 02 Off; 00* On | - |
  | DSW1 | 04 | Cabinet | 00* Upright; 04 Cocktail | - |
  | DSW1 | 18 | Lives | 18 2; 10* 3; 08 4; 00 5 | - |
  | DSW1 | 20 | Rack Test (Cheat) | 20* Off; 00 On | - |
  | DSW1 | C0 | Difficulty | C0 Easy; 80* Medium; 40 Hard; 00 Hardest | - |
  | DSW2 | 0F | Coin A | 00 4 Coins/1 Credit; 08 3 Coins/1 Credit; 04 2 Coins/1 Credit; 09 2 Coins/1 Credit 5/3; 05 2 Coins/1 Credit 4/3; 0C* 1 Coin/1 Credit; 0D 1 Coin/1 Credit 5/6; 03 1 Coin/1 Credit 4/5; 0B 1 Coin/1 Credit 2/3; 02 1 Coin/2 Credits; 07 1 Coin/2 Credits 5/11; 0F 1 Coin/2 Credits 4/9; 0A 1 Coin/3 Credits; 06 1 Coin/4 Credits; 0E 1 Coin/5 Credits; 01 1 Coin/6 Credits | - |
  | DSW2 | F0 | Coin B | 00 4 Coins/1 Credit; 80 3 Coins/1 Credit; 40 2 Coins/1 Credit; 90 2 Coins/1 Credit 5/3; 50 2 Coins/1 Credit 4/3; C0* 1 Coin/1 Credit; D0 1 Coin/1 Credit 5/6; 30 1 Coin/1 Credit 4/5; B0 1 Coin/1 Credit 2/3; 20 1 Coin/2 Credits; 70 1 Coin/2 Credits 5/11; F0 1 Coin/2 Credits 4/9; A0 1 Coin/3 Credits; 60 1 Coin/4 Credits; E0 1 Coin/5 Credits; 10 1 Coin/6 Credits | - |

## Entradas

- Jugadores: 2; monedas: 3; servicio: sí.
- Control `joy`, 4 vías, 1 botones: jugadores 1, 2.
- Puertos (activos bajos). `IN0` (0x90C0): bits 0-3 la palanca 1 (arriba, abajo, izquierda, derecha), 4 a 6 las monedas 1 a 3, y 7 el botón
  1. `IN1` (0x9080): bits 0-3 la palanca 2, que solo se usa en la mesa, 4 el interruptor de prueba, 5 y 6 Start 1 y 2, y 7 el botón 2.
- Entrada de prueba del oráculo: la misma en `mame/entrada.lua` y en `pengorun`, por fotograma. Moneda 1 en los fotogramas 300-302 de cada
  500, Start 1 en los 330-332, y el mando 1 con un control distinto cada 40 fotogramas, los 8 primeros: `((k / 40) * 7 + semilla) mod 5`
  (arriba, abajo, izquierda, derecha y el botón).
- Cada moneda es un pulso de dos cuadros, por mucho que se mantenga (medido en MAME). El juego espera a que pase sin hacer nada más.
- **La partida (G6):** `pengorun --jugar` y, en MAME, `MAME_ENTRADA=jugar`. El juego es determinista, así que los mandos van grabados en
  `tests/partida.txt`: pasa los dos primeros niveles sin perder una vida, en 6400 fotogramas, y ve el primer intermedio. El nivel está en
  0x8812 y las vidas, en 0x8814. La encontró un programa de un solo uso que probaba jugadas al azar desde copias de la máquina.
- **El mueble de mesa** (`--mesa`): el juego voltea la pantalla con el bit 3 del latch en el turno del jugador 2 y lee su mando en `IN1`.
- **La prueba de tableros** (`--tableros`), el «Rack Test» de MAME: da por pasado cada nivel al empezarlo.
- El juego lee esos dos interruptores en el cuadro 0, antes de que MAME haga caso a un guion: las pruebas los ponen en su `cfg` (`MAME_DIP`
  en `placas/comun/tests/compuertas.py`).
- El interruptor de prueba comprueba la RAM y las ROM.

## Cuadro del oráculo

- IRQ de la CPU principal que cuenta como cuadro: la de vídeo, cuando entra en su rutina, 0x0038.
- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): en MAME, la lectura del primer código de la
  rutina con el PC en él; en `pengorun`, justo después de atender la IRQ.

## Regiones del oráculo

Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` (hexadecimal).
Debe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea `Sin pila: no aplica porque …`.
Si la pila queda en medio de la RAM, un tramo por cada lado (por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.

- video main 8000 400
- color main 8400 400
- ram main 8800 800
- ram_sin_pila main 8800 700

La pila nace en 0x8FF0 y en 12 000 fotogramas bajó hasta 0x8FB2 (`pengorun --pila`, en los dos sets). `ram_sin_pila` deja fuera
0x8F00-0x8FFF, que son la pila y los sprites. La posición de los sprites y los registros del sonido solo se escriben: van como eventos.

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
