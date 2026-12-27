#!/usr/bin/env python3
"""Rellena lo que ficha.md y README.md de un juego de CPS1 dejan POR COMPLETAR, sin que nadie lo escriba.

    python placas/cps1/tools/completar.py ID --roms RUTA

RUTA es la carpeta que contiene la de cada juego. Lo que es de la placa se dice igual en todos; lo del juego sale de su propia ficha, de los
perfiles que dejó medir_juego.py y de correr el set padre con el intérprete: a dónde apunta la IRQ, qué regiones lleva el volcado y por dónde
anduvieron las pilas. Una línea sin POR COMPLETAR no se toca, así que lo que alguien corrija a mano se queda.
Solo biblioteca estándar; necesita un compilador de C.
"""
import argparse
import os
import re
import sys
import tempfile

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(PLACA))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(PLACA, "tests"))
import comun  # noqa: E402
from comun import ErrorHerramienta, PENDIENTE  # noqa: E402

FOTOGRAMAS = 3000
PUNTOS_POR_CUADRO, RELOJ_DE_PIXEL = 262 * 512, 8000000

MAPA_68000 = """

  | Direcciones | Qué es |
  |---|---|
  | 0x000000-0x3FFFFF | ROM; lo que no tiene chip se lee como 0 |
  | 0x800000-0x800007 | Entradas de P1 y P2 (joystick y botones 1-3) |
  | 0x800018-0x80001F | Monedas, servicio y Start; interruptores DIP A, B y C |
  | 0x800030-0x800037 | Contadores y bloqueo de monedas |
  | 0x800100-0x80013F | CPS-A (solo escritura) |
  | 0x800140-0x80017F | CPS-B: identificación, multiplicador, botones 4-6 y prioridades; cambia según la placa |
  | 0x800180-0x80018F | Latches de sonido 1 y 2 |
  | 0x900000-0x92FFFF | RAM de vídeo, 192 KiB |
  | 0xFF0000-0xFFFFFF | RAM de trabajo, 64 KiB |
"""
MAPA_Z80 = """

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
  | 0xF00A | Latch 2 |"""


def correr(id_, roms):
    """Lo que dicen --describir, --pila y el volcado del programa del juego, con su set padre."""
    import test_cps1 as t
    cc = t.compilador()
    if not cc:
        raise ErrorHerramienta("sin compilador de C")
    with tempfile.TemporaryDirectory() as d:
        exe, volcado = os.path.join(d, id_ + "run" + (".exe" if os.name == "nt" else "")), os.path.join(d, "volcado.txt")
        t.compilar(cc, exe, t.CPS1RUN + t.del_juego(id_))
        partes = []
        for args in ([], ["--avanzar", "--frames", str(FOTOGRAMAS), "--pila", "--dump-frames", volcado]):
            r = t.ejecutar([exe, os.path.join(roms, id_)] + (args or ["--describir"]))
            if r.returncode:
                raise ErrorHerramienta("%srun %s: %s" % (id_, " ".join(args[:1]), (r.stdout + r.stderr).strip()[-400:]))
            partes.append(r.stdout)
        with open(volcado, encoding="utf-8") as f:
            partes.append("".join(x for x in f if x.startswith("#")))
    return partes


def lo_que_se_midio(describe, pilas, cabecera):
    """{dato: valor} de esas tres salidas."""
    irq = re.search(r"^# irq main ([0-9a-f]+)$", cabecera, re.M)
    regiones = re.findall(r"^# region (\w+ \w+ [0-9a-f]+ [0-9a-f]+)$", cabecera, re.M)
    pila = re.search(r"pilas: supervisor ([0-9A-F]+)-([0-9A-F]+)(?:, usuario ([0-9A-F]+)-([0-9A-F]+))?", pilas)
    lineas = [x.strip() for x in describe.splitlines() if x.strip().startswith(("IRQ de nivel", "Perro", "perro"))]
    if not (irq and regiones and pila and lineas):
        raise ErrorHerramienta("el programa del juego no dijo su IRQ, sus regiones o sus pilas")
    if not any("erro" in x for x in lineas):
        lineas.append("Sin perro guardián")
    return {"irq": int(irq.group(1), 16), "regiones": regiones, "pila": pila.groups(), "lineas": lineas}


def perfiles(texto):
    """[(sets, qué contesta el CPS-B, interruptores)] de <id>_juego.c, como lo escribe medir_juego.py."""
    res = []
    for fila in re.findall(r"\{ \.sets = .*?\} \},", texto, re.S):
        sets = " ".join(re.findall(r'"([^"]*)"', fila.split(".es =")[0])).split()
        reg, valor = re.search(r"\.id_reg = (\w+)", fila), re.search(r"\.id = (\w+)", fila)
        dip = re.search(r"\.dip = \{ (\w+), (\w+), (\w+) \}", fila)
        if not (sets and reg and valor and dip):
            raise ErrorHerramienta("no se entiende un perfil del juego: %s" % fila[:120])
        cpsb = "no contesta ninguna identificación" if reg.group(1) == "CPS1_SIN" else "contesta 0x%04X en su registro 0x%02X" % (
            int(valor.group(1), 0), int(reg.group(1), 0))
        res.append((sets, cpsb, dip.groups()))
    if not res:
        raise ErrorHerramienta("<id>_juego.c no tiene perfiles")
    return res


def mapa_con_extras(texto):
    """MAPA_68000 con los registros de los jugadores 3 y 4, si <id>_juego.c dice que los hay."""
    extra = re.search(r"\.extra = \{ (\w+), (\w+) \}", texto)
    sitios = [int(x, 0) for x in extra.groups()] if extra else []
    cierre = re.search(r"\.extra_cierre = (\w+)", texto)
    filas = "  | 0x%06X | Bloqueo de monedas de P3%s |\n" % (0x800000 + int(cierre.group(1), 0), " y P4" if sitios[1] else "") if cierre else ""
    filas += "".join("  | 0x%06X | Entradas de P%d: joystick, botones 1 y 2, moneda y Start |\n" % (0x800000 + x, 3 + k)
                     for k, x in enumerate(sitios) if x)
    ancla = "  | 0x800180-0x80018F |"
    return MAPA_68000.replace(ancla, filas + ancla)


def regiones_y_pila(m):
    sup_ini, sup_fin, usr_ini, usr_fin = m["pila"]
    alta = [r.split() for r in m["regiones"] if r.startswith("ram_alta_sin_pila")]
    baja = next(r.split() for r in m["regiones"] if r.startswith("ram_baja_sin_pila"))
    cima = int(alta[0][2], 16) if alta else 0x1000000
    corte = int(baja[2], 16) + int(baja[3], 16)
    if corte < 0x1000000:
        texto = "La pila de supervisor nace en 0x%X y no bajó de 0x%s en %d fotogramas de partida. Se deja fuera 0x%X-0x%X: lo que guarda\n" \
                "depende de la instrucción exacta en la que llega la IRQ." % (cima, sup_ini, FOTOGRAMAS, corte, cima - 1)
    else:
        texto = "La pila de supervisor no nace en la RAM de trabajo: en %d fotogramas de partida anduvo entre 0x%s y 0x%s." % (
            FOTOGRAMAS, sup_ini, sup_fin)
    if usr_ini:
        texto += " Las de usuario anduvieron entre 0x%s y 0x%s." % (usr_ini, usr_fin)
    return "\n".join("- " + r for r in m["regiones"]) + "\n\n" + texto + (
        "\n\nLa RAM del Z80 (`zram`) se muestrea cuando el 68000 reconoce la IRQ, que es donde MAME junta las dos CPU. El volcado anota además lo\n"
        "que el Z80 escribe en 0xF000-0xF00F.")


def renglones(id_, texto, m, filas, mapa=MAPA_68000):
    """{cómo empieza la línea pendiente: lo que va en su lugar} de ficha.md."""
    hz = int(re.search(r"^- Reloj del dispositivo en MAME: (\d+) Hz", texto, re.M).group(1))
    por_set = lambda i: "; ".join("%s en %s" % (f[i], ", ".join("`%s`" % s for s in f[0])) if len(filas) > 1 else f[i] for f in filas)
    dips = "; ".join("A %s, B %s y C %s%s" % (f[2] + (" en " + ", ".join("`%s`" % s for s in f[0]) if len(filas) > 1 else "",)) for f in filas)
    prefijo = lambda t: "- %s: " % t
    res = {prefijo("Reloj efectivo del bus"): "%g MHz, el del 68000. Cada acceso al bus cuenta 4 ciclos, sin estados de espera. Un cuadro son %d ciclos "
                                              "(262 líneas de 512 píxeles a 8 MHz)." % (hz / 1e6, hz * PUNTOS_POR_CUADRO // RELOJ_DE_PIXEL),
           prefijo("Mapa de memoria (ROM, RAM, E/S y chips, con direcciones)"):
               "el de la placa común `placas/cps1`. G1 comprueba contra MAME la ROM, qué direcciones son RAM "
               "y lo que se lee donde no hay nada; G2, la E/S. El CPS-B %s (medido; `juegos/%s/src/%s_juego.c`)." % (por_set(1), id_, id_) + mapa,
           prefijo("Vector y nivel de la IRQ de vídeo"): "**nivel 2**, autovector 26 (el vector está en 0x68). En la ROM del set padre apunta a 0x%06X. Se "
                                                         "pide al empezar el vblank (línea 240)." % m["irq"],
           prefijo("Mapa de memoria de la CPU de sonido y de los chips"):
               "el de la placa común, `placas/cps1/src/cps1_sonido.h`." + MAPA_Z80,
           prefijo("Línea en la que se pide la IRQ de vídeo"): "240, el inicio del vblank, como en los demás juegos de la placa. El volcado igual al "
                                                               "de MAME (G2) lo confirma en este.",
           prefijo("Imagen de fábrica"): "no aplica (el set no trae EEPROM ni NVRAM).\n- Interruptores como los lee el 68000 por omisión (byte alto de "
                                         "0x80001A, 0x80001C y 0x80001E, medidos en MAME): %s." % dips,
           prefijo("Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro)"):
               "va por fotograma de vídeo, no por cuadro. En cada 500: moneda 1 en los fotogramas 100-102 y Start 1 en los 130-132. En P1, cada 40 "
               "fotogramas, un control pulsado durante los 8 primeros: el de índice ((k/40)·7 + semilla) mod 10 en la lista derecha, izquierda, abajo, "
               "arriba y botones 1 a 6, con k el fotograma y semilla 1; si toca un botón que el juego no tiene, no se pulsa nada. MAME la pone al "
               "terminar un fotograma y el juego la ve desde el vblank siguiente (`%srun` hace lo mismo)." % id_,
           prefijo("IRQ de la CPU principal que cuenta como cuadro"): "la de vblank, nivel 2 (autovector 26, vector en 0x68). Los fotogramas en los que el "
                                                                      "juego la tiene enmascarada no cuentan.",
           prefijo("Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador)"):
               "en MAME, cuando el 68000 lee el vector; en `%srun`, al terminar la entrada a la interrupción." % id_}
    res = {k: k + v for k, v in res.items()}
    res["- Las IRQ y el perro guardián"] = "\n".join("- %s." % x for x in m["lineas"])
    res["- " + PENDIENTE] = regiones_y_pila(m)
    for que, origen, licencia, version in (
            ("CPU principal (Motorola MC68000)", "`nucleos/m68k` (copia del de `Xalcker/retrorecomp`)", "MIT", "la de su `PROCEDENCIA.md`"),
            ("Zilog Z80", "`nucleos/z80` (de `Xalcker/retrorecomp`), sin cambios", "MIT", "la de su `PROCEDENCIA.md`"),
            ("YM2151 OPM", "`nucleos/ym2151` (port a C de ymfm, de Aaron Giles)", "BSD-3-Clause", "la de su `PROCEDENCIA.md`"),
            ("OKI MSM6295 ADPCM", "`nucleos/okim6295`: port a C de `okim6295.cpp` y `okiadpcm.cpp` de MAME", "BSD-3-Clause (la de MAME)",
             "la de su `PROCEDENCIA.md`"),
            ("Chips de vídeo y de E/S", "`placas/cps1/src/cps1_video.c`: port a C de `cps1_v.cpp` de MAME (Paul Leaman). La E/S, el CPS-B y el mapeador de "
             "este juego (`src/%s_juego.c`) se midieron en MAME, sin leer su código" % id_, "BSD-3-Clause (la de MAME) y MIT", "MAME 0.289"),
            ("Cargador de sets y EEPROM", "El común ([`placas/comun`](../../placas/comun/README.md)) con `placas/cps1/src/cps1_load.c`; sin EEPROM", "MIT",
             "este repo")):
        res["| %s | %s" % (que, PENDIENTE)] = "| %s | %s | %s | %s |" % (que, origen, licencia, version)
    return res


def cambiar(texto, nuevos):
    """El texto con cada línea pendiente cambiada por la suya. Las que no están en `nuevos` se quedan como están."""
    lineas = []
    for linea in texto.split("\n"):
        clave = next((k for k in nuevos if linea.startswith(k)), None) if PENDIENTE in linea else None
        lineas.append(nuevos[clave] if clave else linea)
    return "\n".join(lineas)


def del_readme(jugadores, botones):
    cuantos = "%d jugadores" % jugadores if jugadores > 1 else "un jugador"
    return {PENDIENTE + " (G7): cuántos juegan":
            "Son %s y %d botones por jugador. Qué hace cada botón no está anotado: el juego se dio de alta solo (`tools/alta/auto.py`). F2 es el\n"
            "interruptor de prueba, que abre el menú de servicio del arcade si el juego lo tiene.\n\n"
            "La placa no tiene memoria no volátil: los récords se pierden al cerrar, como en el arcade al apagarlo. El estado guardado sirve\n"
            "para la misma versión del programa y el mismo set; si cambia cualquiera de los dos, se rechaza." % (cuantos, botones),
            "[`ESTADO.md`](ESTADO.md). Lo que falta:":
            "[`ESTADO.md`](ESTADO.md). Lo que falta: que alguien lo juegue en la ventana. Las comprobaciones ven que los mandos cambian la\n"
            "partida y que es la de MAME, no si se puede terminar."}


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Rellena lo que la ficha y el README de un juego de CPS1 dejan por completar.")
    ap.add_argument("id")
    ap.add_argument("--roms", required=True, help="la carpeta que contiene la de cada juego")
    args = ap.parse_args(argv)
    carpeta = os.path.join(RAIZ, "juegos", args.id)
    rutas = [os.path.join(carpeta, n) for n in ("ficha.md", "README.md", os.path.join("src", args.id + "_juego.c"))]
    try:
        textos = []
        for ruta in rutas:
            with open(ruta, encoding="utf-8") as f:
                textos.append(f.read())
        ficha, readme, juego = textos
        _, campos, _, _ = comun.parsear_ficha(ficha)
        fila = comun.tabla_de_sets(campos.get("Sets", ""))[0][args.id]
        nuevos = renglones(args.id, ficha, lo_que_se_midio(*correr(args.id, args.roms)), perfiles(juego), mapa_con_extras(juego))
        for ruta, texto in ((rutas[0], cambiar(ficha, nuevos)), (rutas[1], cambiar(readme, del_readme(int(fila.jugadores), int(fila.botones))))):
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
