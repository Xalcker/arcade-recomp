# arcade: el programa que se abre

Lista los juegos del repo con sus versiones, busca tus ROM, recompila el que elijas y lo lanza en la
[ventana común](../frontal/README.md). Ver el [estándar](../docs/ESTANDAR.md).

## Compilarlo

Hacen falta CMake 3.20 o más reciente, Ninja, clang (LLVM) y SDL 3 (dónde sacarlo:
[`frontal/README.md`](../frontal/README.md)). Desde la raíz del repo:

```powershell
$env:SDL3_DIR = 'C:\ruta\a\SDL3-3.4.22\cmake'
```

```powershell
cmake -S arcade -B build/arcade -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release
```

```powershell
cmake --build build/arcade
```

Solo se compila una vez: los juegos los prepara él, con esos mismos CMake, Ninja, clang y SDL3. No descarga nada.

## Usarlo

```powershell
.\build\arcade\arcade.exe
```

| Tecla | Mando | |
|---|---|---|
| Flechas | Cruceta o palanca | Moverse |
| Enter | A | Jugar. La primera vez prepara el juego, y se ve cuánto falta |
| Derecha | Derecha | Las versiones del juego |
| Esc | B | Volver; en la lista de juegos, salir |
| F11 o Alt+Enter | | Pantalla completa (la misma opción que en los juegos) |

Cada juego dice **listo** (ya preparado), **por preparar** (están sus ROM), **incompleto** o **sin ROM**, y abajo se lee qué falta.
Enter en un juego abre el set padre o, si no tiene sus ROM, la primera versión que las tenga. Al cerrar el juego se vuelve a la lista.

Desde la línea de órdenes:

```
arcade SET [opciones del juego]     lo prepara si hace falta y lo abre: arcade ssridersj --escala 4
arcade --lista [TEXTO]              los juegos, o los sets con ese texto en el nombre o en el título
arcade --verificar [SET]...         comprueba las ROM leyéndolas (la lista solo mira nombres y tamaños); sin nada, todas
arcade --preparar SET...            prepara sin abrir
arcade -- OPCIONES                  la lista, y esas opciones para todo juego que se abra desde ella
```

Las opciones de los juegos están en [`frontal/README.md`](../frontal/README.md). Los juegos guardan en `arcade_datos/<juego>/`, en la
raíz del repo, igual que si los abres a mano desde ahí.

## Las ROM

Son las de MAME 0.289, en `.zip` o descomprimidas. Por omisión se buscan en `roms/`, en la raíz del repo. Se pueden tener en varias carpetas, como el `rompath` de MAME: se agregan en **Carpetas de ROM**, o así, y se recuerdan en
`arcade_datos/arcade.ini`:

```powershell
.\build\arcade\arcade.exe --roms "C:\ruta\roms;D:\otras"
```

En `.zip` valen las tres formas de MAME, y se pueden mezclar:

| | `roms/sf2.zip` | `roms/sf2ua.zip` |
|---|---|---|
| Merged | El padre y todos sus clones | No hace falta |
| Split | El padre | Solo lo que cambia; hace falta también el del padre |
| Non-merged | El padre | El clon entero |

Los archivos se reconocen por su tamaño y su CRC-32, así que da igual cómo se llamen dentro del `.zip`. Los `.7z` no se leen.

Algún juego pide además la ROM de un chip, que en MAME va en su propio `.zip` porque la comparten varios: los de CPS1 con QSound necesitan
`qsound.zip`. Va con los demás en `roms/`, o en la carpeta del juego, y también vale descomprimida (`roms/qsound/dl-1425.bin`).

Descomprimidas valen dos formas de ordenarlas: los clones dentro de su padre (`roms/sf2/sf2ua/`) o cada set en su carpeta
(`roms/sf2ua/` junto a `roms/sf2/`). Lo que no esté en la carpeta de un set se busca en la de su padre y en las de sus demás clones, y
después en los `.zip`.

## Cómo funciona

- Los juegos y sus sets salen de los `juegos/*/juego.json`, que se generan desde la ficha de cada uno
  ([`placas/comun`](../placas/comun/README.md)). Un juego nuevo aparece al agregar su carpeta: aquí no se anota.
- Cada set se prepara en `build/juegos/<set>/`, aparte de los `build/<juego>/` que hagas tú. Antes se comprueba el CRC-32 de sus ROM.
  CMake y Ninja corren siempre; si no cambió nada, tardan menos de un segundo. Lo que escriben queda en `arcade.log`, en esa carpeta.
- Cancelar no pierde lo hecho: la siguiente vez sigue desde ahí. Para empezar de cero un set, borra su carpeta.

| Archivo | |
|---|---|
| [`src/json.h`](src/json.h) | Un lector de JSON pequeño |
| [`src/catalogo.h`](src/catalogo.h) | Los juegos y sus sets |
| [`src/carpetas.h`](src/carpetas.h) | La lista de carpetas de ROM |
| [`src/comprobar.h`](src/comprobar.h) | Busca y comprueba las ROM, en el mismo orden que los cargadores |
| [`src/preparar.h`](src/preparar.h) | CMake y Ninja en segundo plano |
| [`src/lista.h`](src/lista.h) | La pantalla, sin SDL |
| [`src/principal.c`](src/principal.c) | El programa |

El texto, los mandos, la configuración y `--foto` son los de `frontal/`.

## Lo que falta

- «Volver a arcade» desde el menú de un juego, que guarde el estado, y «Continuar» en la lista. Hoy se sale con **Salir**.
- Probarlo en macOS y en Linux.

## Probar

```powershell
python -m unittest discover -s arcade/tests
```

Compila el programa y lo corre contra un repo de mentira, en una ruta con espacios y acentos, con juegos que se preparan y se abren de
verdad; sin ventana a la vista y sin ROM. Sin `SDL3_DIR` solo corre lo que no depende de SDL. A mano, `--guion`, `--cuadros` y
`--foto` sirven como en los juegos.
