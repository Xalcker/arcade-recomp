#!/usr/bin/env python3
"""Rellena lo que ficha.md y README.md de un juego de la placa de Pac-Man dejan POR COMPLETAR, sin que nadie lo escriba.

    python placas/namco-pacman/tools/completar.py ID --roms RUTA

RUTA es la carpeta que contiene la de cada juego. Lo que es de la placa se dice igual en todos; lo del juego sale de correr sus sets con el
intérprete: qué dice el perfil de cada uno (tools/perfil.c), con qué modo de interrupción trabaja, qué regiones lleva el volcado y por dónde
anduvo la pila. Una línea sin POR COMPLETAR no se toca, así que lo que alguien corrija a mano se queda.
Solo biblioteca estándar; necesita un compilador de C.
"""
import argparse
import os
import re
import sys
import tempfile
import textwrap

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(PLACA))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tests"))
import comun  # noqa: E402
from comun import ErrorHerramienta, PENDIENTE  # noqa: E402

FOTOGRAMAS = 3000
SIN_SALIDA = 0xFF                   # PAC_SIN_SALIDA
PALANCA = "arriba, izquierda, derecha y abajo"

MAPA = """

  | Direcciones | Espejo | Lectura | Escritura |
  |---|---|---|---|
%s
  | 0x4000-0x43FF | 0xA000 | RAM de vídeo: la loseta | la misma |
  | 0x4400-0x47FF | 0xA000 | RAM de color: la paleta de la loseta | la misma |
  | 0x4800-0x4BFF | 0xA000 | 0x%02X: no hay ningún chip habilitado | nada |
  | 0x4C00-0x4FEF | 0xA000 | RAM de trabajo | la misma |
  | 0x4FF0-0x4FFF | 0xA000 | RAM de los 8 sprites (forma y paleta) | la misma |
  | 0x5000-0x5007 | 0xAF38 | `IN0` | latch LS259, un bit por dirección: %s |
  | 0x5040 | 0xAF3F | `IN1` | los registros del sonido y de los sprites, en su fila |
  | 0x5080 | 0xAF3F | `DSW1` | lo mismo |
  | 0x%04X-0x%04X | 0xAF00 | la de arriba que toque | registros del WSG (4 bits), uno por dirección |
  | 0x%04X-0x%04X | 0xAF00 | la de arriba que toque | posición X e Y de los 8 sprites |
  | 0x50C0 | 0xAF3F | `DSW2` | perro guardián |
  | Puerto 0x00 | — | nada | el byte del vector de la interrupción |"""
ROM_REPETIDA = "  | 0x0000-0x3FFF | 0x8000 | ROM, 16 KB | nada |"
ROM_ALTA = "  | 0x0000-0x3FFF | — | ROM, 16 KB | nada |\n  | 0x8000-0xBFFF | — | otros 16 KB de ROM | nada |"


def correr(id_, roms):
    """Lo que dicen el programa del juego (--describir, la cabecera del volcado y la pila de cada set) y perfil.c."""
    import compuertas
    juego = compuertas.Juego(os.path.join(RAIZ, "juegos", id_))
    carpeta = os.path.join(roms, id_)

    def pedir(exe, *args):
        r = compuertas.ejecutar(exe, *args)
        if r.returncode:
            raise ErrorHerramienta("%s %s: %s" % (os.path.basename(exe), " ".join(map(str, args[1:3])), (r.stdout + r.stderr).strip()[-400:]))
        return r.stdout
    with tempfile.TemporaryDirectory() as d:
        compilador = compuertas.Compilador(juego, d)
        run, volcado = compilador.run(), os.path.join(d, "volcado.txt")
        describe = pedir(run, carpeta, "--describir")
        pilas = "".join(pedir(run, carpeta, "--set", s, "--jugar", "--frames", FOTOGRAMAS, "--pila") for s in juego.sets)
        pedir(run, carpeta, "--frames", FOTOGRAMAS, "--dump-frames", volcado, "--dump-samples", 2)
        with open(volcado, encoding="utf-8") as f:
            cabecera = "".join(x for x in f if x.startswith("#"))
        perfiles = pedir(compilador.programa("perfil", [os.path.join(PLACA, "tools", "perfil.c")]), carpeta, 1500)
    return describe, pilas, cabecera, perfiles


def lo_que_se_midio(describe, pilas, cabecera, perfiles):
    """{dato: valor} de esas cuatro salidas."""
    regiones = re.findall(r"^# region (\w+ \w+ [0-9a-f]+ [0-9a-f]+)$", cabecera, re.M)
    pila = re.findall(r"pila: ([0-9A-F]+)-([0-9A-F]+)", pilas)
    lineas = [x.strip() for x in describe.splitlines() if x.strip().startswith(("IRQ de nivel", "perro"))]
    sets = {}
    for linea in perfiles.splitlines():
        palabras = linea.split()
        sets[palabras[1]] = {k: int(v, 16) for k, v in zip(palabras[2::2], palabras[3::2])}
    if not (regiones and pila and len(lineas) == 2 and sets):
        raise ErrorHerramienta("el programa del juego no dijo sus IRQ, sus regiones, sus pilas o sus perfiles")
    return {"regiones": regiones, "pila": (min(int(a, 16) for a, _ in pila), max(int(b, 16) for _, b in pila)),
            "lineas": [x[0].upper() + x[1:] for x in lineas], "sets": sets}


def por_set(sets, que):
    """«esto» si todos los sets dan lo mismo, o «esto en `a`, `b`; aquello en `c`». El primero, sin nombrar los suyos si son más que los demás."""
    grupos = {}
    for s, v in sets.items():
        grupos.setdefault(que(v), []).append(s)
    if len(grupos) == 1:
        return next(iter(grupos))
    orden = sorted(grupos.items(), key=lambda g: -len(g[1]))
    resto = "; ".join("%s en %s" % (v, ", ".join("`%s`" % s for s in ss)) for v, ss in orden[1:])
    return "%s; %s" % (orden[0][0], resto)


def de_los_mandos(p):
    """Los dos puertos de un perfil, en palabras."""
    nombres = (("boton1", "el botón del jugador 1"), ("boton2", "el botón del jugador 2"), ("moneda1", "la moneda 1"), ("moneda2", "la moneda 2"),
               ("credito", "el crédito de servicio"), ("start1", "Start 1"), ("start2", "Start 2"), ("prueba", "el interruptor de prueba"),
               ("mesa", "el tipo de mueble"), ("tableros", "la prueba de tableros"))
    partes = []
    for i, puerto in enumerate(("`IN0` (0x5000)", "`IN1` (0x5040)")):
        suyos = [((p[k] >> 8 * i & 0xFF).bit_length() - 1, n) for k, n in nombres if p[k] >> 8 * i & 0xFF]
        partes.append("%s: bits 0-3 la palanca %d (%s)%s" % (puerto, i + 1, PALANCA, "".join(", %d %s" % x for x in sorted(suyos))))
    return "%s. Sin tocar nada se lee 0x%02X y 0x%02X" % ("; ".join(partes), p["reposo"] & 0xFF, p["reposo"] >> 8)


def de_la_irq(p):
    if p["im"] != 2:
        return "IM %d, con la rutina en 0x0038" % p["im"]
    cambios = ["0x%02X por 0x%02X" % (v >> 8, v & 0xFF) for v in (p["vector0"], p["vector1"]) if v]
    return "IM 2, con la entrada de la tabla en 0x%02X%02X%s" % (p["i"], p["vector"], ". La placa cambia el byte que escribe el juego: " +
                                                                 " y ".join(cambios) if cambios else "")


def renglones(id_, texto, m):
    """{cómo empieza la línea pendiente: lo que va en su lugar} de ficha.md."""
    hz = int(re.search(r"^- Reloj del dispositivo en MAME: (\d+) Hz", texto, re.M).group(1))
    sets, botones = m["sets"], any(p["boton1"] for p in m["sets"].values())
    if len({p["rom_alta"] for p in sets.values()}) == 1:
        rom = ROM_ALTA if next(iter(sets.values()))["rom_alta"] else ROM_REPETIDA
    else:
        rom = "  | 0x0000-0x3FFF | 0x8000 en unos sets | ROM, 16 KB | nada |\n  | 0x8000-0xBFFF | — | en los demás sets, otros 16 KB de ROM | nada |"
        rom += "\n  | — | — | con esos 16 KB: %s | — |" % ", ".join("`%s`" % s for s, p in sets.items() if p["rom_alta"])
    cruzados = [s for s, p in sets.items() if p["tramos"]]
    cables = "Los chips de %s llevan líneas cruzadas: cuáles, en `src/%s_juego.c`; las endereza el cargador." % (
        "todos los sets" if len(cruzados) == len(sets) else ", ".join("`%s`" % s for s in cruzados), id_) if cruzados else \
        "Ningún chip lleva las líneas cruzadas."
    abajo, arriba = m["pila"]
    mapas = {tuple(p[k] for k in ("sonido", "sprites", "nadie", "irq", "altavoz", "volteo", "corridos", "girados")) for p in sets.values()}
    if len(mapas) > 1:
        raise ErrorHerramienta("sus sets no tienen el sonido y los sprites en el mismo lugar: la tabla del mapa se escribe a mano")
    sonido, sprites, nadie, irq, altavoz, volteo, corridos, girados = next(iter(mapas))
    if girados:
        cables += " Los sprites van girados 180 grados, ellos y su posición."
    elif corridos != 3:
        cables += " De los primeros sprites salen corridos un píxel %d, y no 3 como en Pac-Man." % corridos
    latch = ", ".join("%d %s" % x for x in sorted(((irq, "IRQ"), (altavoz, "sonido"), (volteo, "volteo"))) if x[0] != SIN_SALIDA)
    latch += (", 4 y 5 luces de Start, 6 monedero, 7 contador de monedas" if (irq, altavoz, volteo) == (0, 1, 3) else
              ". Lo que hagan las demás no se oye ni se ve") + (". El sonido está siempre encendido" if altavoz == SIN_SALIDA else "") + (
              ". Ninguna voltea la imagen" if volteo == SIN_SALIDA else "")
    enciende = "el sonido está siempre encendido" if altavoz == SIN_SALIDA else "el bit\n  %d del latch enciende el sonido" % altavoz
    sonido, sprites = 0x5000 + sonido, 0x5000 + sprites
    prefijo = lambda t: "- %s: " % t
    res = {
        prefijo("Reloj efectivo del bus"): "%g MHz (el cristal de 18.432 MHz entre 6), sin esperas." % (hz / 1e6),
        prefijo("Mapa de memoria (ROM, RAM, E/S y chips, con direcciones)"):
            "el de la placa común `placas/namco-pacman`; medido en\n  MAME en todos los sets. El espejo son los bits de la dirección que la placa "
            "no mira:" + MAPA % (rom, nadie, latch, sonido, sonido + 0x1F, sprites, sprites + 0xF) + "\n\n  " + cables,
        prefijo("Vector y nivel de la IRQ de vídeo"): "la única línea INT del Z80. %s." % por_set(sets, de_la_irq),
        prefijo("Mapa de memoria de la CPU de sonido y de los chips"):
            "no hay CPU de sonido. Los registros del WSG están en 0x%04X-0x%04X del Z80 y %s. Lo que hace "
            "cada registro está en [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md)." % (sonido, sonido + 0x1F, enciende),
        prefijo("Línea en la que se pide la IRQ de vídeo"):
            "la 224, al empezar el vblank, si el bit %d del latch está en 1. Sigue pedida hasta que el\n  juego lo pone en 0. Lo que se midió de la "
            "placa está en la ficha de [`puckman`](../puckman/ficha.md)." % irq,
        prefijo("Imagen de fábrica"): "ninguna. El récord se pierde al apagar la máquina.\n- Interruptores de fábrica, como los lee el juego: `DSW1` "
                                      "y `DSW2`: %s." % por_set(sets, lambda p: "0x%02X y 0x%02X" % (p["dsw1"], p["dsw2"])),
        prefijo("Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro)"):
            "la misma en `mame/entrada.lua` y en `%srun`, por fotograma.\n  Moneda 1 en los fotogramas 300-302 de cada 500, Start 1 en los 330-332, y "
            "los controles del jugador 1, uno distinto cada 40 fotogramas, los\n  8 primeros: `((k / 40) * 7 + semilla) mod %d` (arriba, abajo, "
            "izquierda, derecha%s), con semilla 1. En el fotograma 0, nada.\n%s" % (
                id_, 5 if botones else 4, " y el botón" if botones else "",
                textwrap.fill("- Puertos, medidos en todos los sets. %s." % por_set(sets, de_los_mandos), 140, subsequent_indent="  ")),
        prefijo("IRQ de la CPU principal que cuenta como cuadro"): "la de vídeo, cuando entra en su rutina. Los fotogramas en los que el juego la\n  tiene "
                                                                   "cerrada no cuentan.",
        prefijo("Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador)"):
            "en MAME, la lectura del primer código de la\n  rutina con el PC en él (`mame/irq.lua` dice dónde está); en `%srun`, justo después de "
            "atender la IRQ." % id_}
    res = {k: k + v for k, v in res.items()}
    res["- Las IRQ y el perro guardián"] = "\n".join("- %s." % x for x in m["lineas"])
    res["- " + PENDIENTE] = "%s\n\nLa pila anduvo entre 0x%04X y 0x%04X en %d fotogramas de partida (`%srun --pila`). `ram_sin_pila` deja fuera " \
                            "0x4F00-0x4FFF%s. La posición de los\nsprites y los registros del sonido solo se escriben: van como eventos." % (
                                "\n".join("- " + r for r in m["regiones"]), abajo, arriba, FOTOGRAMAS, id_,
                                ", que son ella y los sprites" if abajo >= 0x4F00 else "")
    retro = "MIT (retrorecomp, mismo titular)"
    for que, origen, licencia, version in (
            ("CPU principal (Zilog Z80)", "[`nucleos/z80`](../../nucleos/z80/PROCEDENCIA.md) y el recompilador "
             "[`nucleos/z80_gen`](../../nucleos/z80_gen/PROCEDENCIA.md)", retro, "la de su `PROCEDENCIA.md`"),
            ("Namco WSG", "Código propio, [`nucleos/namco_wsg`](../../nucleos/namco_wsg/PROCEDENCIA.md), a partir de lo medido en MAME", "MIT (este repo)",
             "MAME 0.289 como referencia"),
            ("Chips de vídeo y de E/S", "Código propio, `placas/namco-pacman`, con MAME solo como referencia de datos y comportamiento", "MIT (este repo)",
             "MAME 0.289 como referencia"),
            ("Cargador de sets y EEPROM", "El común ([`placas/comun`](../../placas/comun/README.md)). El juego no tiene EEPROM ni NVRAM", "MIT (este repo)",
             "Este repo")):
        res["| %s | %s" % (que, PENDIENTE)] = "| %s | %s | %s | %s |" % (que, origen, licencia, version)
    return res


def cambiar(texto, nuevos):
    """El texto con cada línea pendiente cambiada por la suya. Las que no están en `nuevos` se quedan como están."""
    lineas = []
    for linea in texto.split("\n"):
        clave = next((k for k in nuevos if linea.startswith(k)), None) if PENDIENTE in linea else None
        lineas.append(nuevos[clave] if clave else linea)
    return "\n".join(lineas)


def del_readme(jugadores, sets):
    p = next(iter(sets.values()))
    cuantos = "Juega uno solo" if jugadores < 2 else "Juegan dos a la vez, cada uno con su mando" if p["a_la_vez"] else \
        "Juegan dos por turnos, como en el mueble vertical: cualquiera de los dos mandos\nmueve al que le toca"
    boton = "la palanca y el botón 1. Qué hace el botón no está anotado" if p["boton1"] else "la palanca, sin botones"
    f2 = "F2 pone o quita el interruptor de prueba." if p["prueba"] else "F2 no hace nada: el juego no tiene interruptor de prueba en sus mandos."
    return {PENDIENTE + " (G7): cuántos juegan":
            "%s. Se juega con %s.\n%s Los interruptores DIP se cambian en el menú (en el programa sin ventana, con `--dip`).\n\n"
            "La placa no guarda nada al apagar: el récord se pierde, como en el arcade. El estado guardado sirve para la misma versión del\n"
            "programa y el mismo set; si cambia cualquiera de los dos, se rechaza." % (cuantos, boton, f2),
            "[`ESTADO.md`](ESTADO.md). Lo que falta:":
            "[`ESTADO.md`](ESTADO.md). Lo que falta: que alguien lo juegue en la ventana. Las comprobaciones ven que los mandos cambian la\n"
            "partida y que es la de MAME, no si se puede terminar."}


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Rellena lo que la ficha y el README de un juego de la placa de Pac-Man dejan por completar.")
    ap.add_argument("id")
    ap.add_argument("--roms", required=True, help="la carpeta que contiene la de cada juego")
    args = ap.parse_args(argv)
    carpeta = os.path.join(RAIZ, "juegos", args.id)
    rutas = [os.path.join(carpeta, n) for n in ("ficha.md", "README.md")]
    try:
        textos = []
        for ruta in rutas:
            with open(ruta, encoding="utf-8") as f:
                textos.append(f.read())
        ficha, readme = textos
        fila = comun.tabla_de_sets(comun.parsear_ficha(ficha)[1].get("Sets", ""))[0][args.id]
        m = lo_que_se_midio(*correr(args.id, args.roms))
        for ruta, texto in ((rutas[0], cambiar(ficha, renglones(args.id, ficha, m))), (rutas[1], cambiar(readme.replace("`--avanzar`", "`--jugar`"), del_readme(int(fila.jugadores), m["sets"])))):
            with open(ruta, "w", encoding="utf-8", newline="\n") as f:
                f.write(texto)
            quedan = [x.strip()[:80] for x in texto.splitlines()[5:] if PENDIENTE in x]
            print("%s: %s" % (os.path.basename(ruta), "completo" if not quedan else "quedan pendientes: " + "; ".join(quedan)))
    except (ErrorHerramienta, OSError, AssertionError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
