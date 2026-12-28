# uPD4990A: procedencia

El reloj de tiempo real de NEC que llevan las placas MVS de Neo Geo (y otras placas arcade): calendario con registro de desplazamiento en
serie y un pulso de tiempo (TP). Escrito el 28 de diciembre de 2026 para la placa Neo Geo.

## De dónde sale

Es un **port a C** de `upd4990a_device` de MAME 0.289 (`src/devices/machine/upd1990a.cpp` y `upd1990a.h`, etiqueta `mame0289` de
`mamedev/mame`), con lo que usa de `device_rtc_interface`: que el calendario avance cada segundo, con años bisiestos.

## Licencia

**BSD-3-Clause**, de Curt Coder y hap (`copyright-holders: Curt Coder, hap`). El aviso está en `upd4990a.c` y `upd4990a.h` y no se puede
quitar (`test_upd4990a.py` lo comprueba). El resto de arcade-recomp es MIT.

## Qué cambia respecto del original

1. Solo la variante 4990A, y como la deja conectada Neo Geo: seleccionada, con la salida habilitada y C0, C1 y C2 en alto, o sea en modo
   serie. Las líneas CS, OE y C0 a C2 no se escriben.
2. Sin temporizadores de MAME: el chip hace lo que vence cuando quien lo usa le escribe o le lee y le dice en qué instante está, en las
   unidades que él elija. Los pulsos se calculan desde que empezaron, así que un periodo que no cabe entero no se va corriendo.
3. La hora de encendido la pone la placa (MAME toma la del equipo).

Como en MAME, TIME SET no deja el calendario detenido: lo detiene y enseguida reprograma su temporizador, que queda andando.

## Quién lo usa

- La placa Neo Geo (`placas/neogeo`).

## Pruebas

```powershell
uv run python -m unittest discover -s nucleos/upd4990a -p "test_*.py"
```

`test_upd4990a.c` lo maneja como la BIOS, en serie: lee la hora, la pone, comprueba el pulso de tiempo y los bisiestos.
