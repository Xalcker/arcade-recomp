#!/usr/bin/env python3
"""Qué CPU y qué placas abren más juegos: las dos tablas de docs/FAMILIAS.md, contadas en `mame -listxml` y en lo que ya hay en el repo.

    python tools/alta/familias.py [--mame RUTA | --xml ARCHIVO]     las imprime
    python tools/alta/familias.py --escribir ...                    las pone en docs/FAMILIAS.md, entre sus marcas

Un juego cuenta si es un padre que MAME da por jugable (`good` o `imperfect`), con monedas y controles de arcade. No cuentan los pinballs ni las
tragamonedas, ni los de mahjong, teclado o solo botones. Una CPU está cubierta si su carpeta está en nucleos/. Dos chips van en la misma familia si
un solo núcleo los puede correr; eso no dice que ya los corra todos (un 68010 o un 6803 piden sus diferencias). Solo biblioteca estándar.
"""
import argparse
import collections
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comun  # noqa: E402
import nuevo_juego  # noqa: E402

RAIZ = nuevo_juego.RAIZ
GUIA = os.path.join(RAIZ, "docs", "FAMILIAS.md")
OTRAS_CARPETAS = {"pinball", "bfm", "barcrest", "jpm", "igt", "maygay", "adp", "aristocrat", "sigma", "amcoe", "acorn", "skeleton"}
OTROS_CONTROLES = {"gambling", "mahjong", "hanafuda", "keypad", "keyboard"}
# MAME los marca como CPU porque corren por tramos, pero no tienen programa
NO_ES_CPU = re.compile(r"POKEY|CIA|DMA|DMAU|Data Link|Netlist")
# (familia, los nombres que le da MAME, su carpeta en nucleos/). El orden importa: gana la primera que coincide
FAMILIAS = [(n, re.compile(p), c) for n, p, c in (
    ("68020 a 68040", r"MC68EC020|MC68020|MC68EC030|MC68030|MC68040|MC68EC040|MC68LC040", "m68020"),
    ("68000 / 68010", r"MC68000|MC68010|FD1094|FD1089|TMP6830[13]|MC68HC000|MC68008|SCC68070", "m68k"),
    ("6809 / 6309 / Konami", r"MC6809|HD6309|KONAMI-1|KONAMI CPU|6809", "m6809"),
    ("6805", r"MC68705|HD63705|MC6805|MC68HC05|MC146805", "m6805"),
    ("6800 / 6803 / HD6301", r"MC680[0238]\b|MC6801|HD6301|HD6303|HD63701|NSC8105", "hd6301"),
    ("Z80", r"Zilog Z80|MC-8123|Sega 31[57]-|HD64180|HD647180|Z8S180|Z84C|TC009[01]LVC|ST0016|KL5C80|NSC800|Z180", "z80"),
    ("8080 / 8085", r"Intel 808[05]", "i8080"),
    ("6502 y variantes", r"6502|65C02|6507|6510|RP2A03|DECO 222|DECO CPU-7|DECO C10707|DECO16|M50734|M37450|M50747", "m6502"),
    ("HuC6280", r"HuC6280", "huc6280"),
    ("65816 / M377xx", r"M377\d\d|5A22|G65816|65C816", "m65816"),
    ("8086 / NEC V20 a V53", r"NEC V[2345]\d|Intel 8088|Intel 8086|Intel 8018[68]", "v30"),
    ("NEC V60 / V70", r"NEC V60|NEC V70", "v60"),
    ("x86 de 32 bits", r"I386|I486|Pentium|Celeron|Athlon|MediaGX", "i386"),
    ("MCS-51", r"Intel 8[07]5[1248]|Intel 803[12]|Intel 80C[35][12]|Intel 87C5|AT89C5|DS5002|80C51", "mcs51"),
    ("MCS-48", r"Intel 80[34][0-9]|Intel 874[1289]|M58715|uPD7751|MB8884", "mcs48"),
    ("PIC16", r"PIC16", "pic16"),
    ("SH-2", r"SH-2|SH-1", "sh2"),
    ("SH-3 / SH-4", r"SH-4|SH-3|SH77", "sh4"),
    ("PlayStation (MIPS I)", r"CXD|R3041|R3051|R3000|R3052|R3081", "mips1"),
    ("MIPS III en adelante", r"R5000|VR43|R4600|R4700|R4650|RM7000|QED5271|VR5500|R4400|TX4925", "mips3"),
    ("TMS340x0", r"TMS340", "tms340"),
    ("ARM", r"^ARM|IGS036|IGS 027|XScale|ARM CPU", "arm"),
    ("Hyperstone", r"hyperstone|GMS30C", "hyperstone"),
    ("PowerPC", r"PowerPC", "ppc"),
    ("H8", r"H8/|H8S", "h8"),
    ("S2650", r"2650", "s2650"),
    ("ADSP-21xx", r"ADSP-2", "adsp21xx"),
    ("TMS320C1x / C2x", r"TMS320C[12]\d?\b|TMS32020", "tms320"),
    ("ES5510", r"ES5510", "es5510"),
)]
_familias = {}


def familia(chip):
    """La familia de una CPU, por el nombre que le da MAME; el mismo nombre si no es de ninguna, o None si no es una CPU."""
    if chip not in _familias:
        _familias[chip] = None if NO_ES_CPU.search(chip) else next((n for n, p, _ in FAMILIAS if p.search(chip)), chip)
    return _familias[chip]


def en_el_repo(raiz=RAIZ):
    """{familia: «recompilador» o «intérprete»}, según las carpetas de nucleos/."""
    hay = lambda n: os.path.isdir(os.path.join(raiz, "nucleos", n))  # noqa: E731
    return {n: "recompilador" if hay(c + "_gen") else "intérprete" for n, _, c in FAMILIAS if hay(c)}


class Juego:
    """Un padre de MAME: su archivo y las familias de sus CPU, la principal primero y con repetidas."""

    def __init__(self, nombre, archivo, cpus):
        self.nombre, self.archivo, self.cpus = nombre, archivo, cpus
        self.familias, self.principal = frozenset(cpus), cpus[0]
        self.repite = cpus.count(cpus[0]) > 1


def leer(origen):
    """[Juego] de un `mame -listxml` abierto (un archivo o una tubería)."""
    juegos, raiz = [], None
    for suceso, m in ET.iterparse(origen, events=("start", "end")):
        if raiz is None:
            raiz = m
        if suceso != "end" or m.tag != "machine":
            continue
        entrada, driver = m.find("input"), m.find("driver")
        controles = {c.get("type") for c in entrada.findall("control")} if entrada is not None else set()
        archivo = m.get("sourcefile") or ""
        cpus = [f for f in (familia(c.get("name")) for c in m.findall("chip") if c.get("type") == "cpu") if f]
        if (cpus and controles and not controles & OTROS_CONTROLES and controles != {"only_buttons"} and int(entrada.get("coins") or 0) > 0
                and driver is not None and driver.get("status") in ("good", "imperfect") and archivo.split("/")[0] not in OTRAS_CARPETAS
                and not m.get("cloneof") and m.get("runnable") != "no" and "yes" not in (m.get("isbios"), m.get("isdevice"), m.get("ismechanical"))):
            juegos.append(Juego(m.get("name"), archivo, cpus))
        raiz.clear()
    return juegos


def orden(juegos, hay, cuantas):
    """[(familia, juegos con todas sus CPU cubiertas al sumarla)]: primero las que hay y luego las que faltan, siempre la que más suma."""
    tiene, res = set(), []
    todas = {f for j in juegos for f in j.familias}
    for grupo, tope in ((todas & set(hay), len(todas)), (todas - set(hay), cuantas)):
        for _ in range(min(tope, len(grupo))):
            cubre = lambda f: sum(j.familias <= tiene | {f} for j in juegos)  # noqa: E731
            mejor = max(sorted(grupo - tiene), key=lambda f: (cubre(f), sum(f in j.familias for j in juegos)))
            tiene.add(mejor)
            res.append((mejor, sum(j.familias <= tiene for j in juegos)))
    return res


def tabla_cpu(juegos, hay, cuantas=10):
    filas = ["| Familia | En el repo | Juegos que la llevan | Como principal | Juegos con todas sus CPU, sumando las de arriba |", "|---|---|---|---|---|"]
    for f, todas in orden(juegos, hay, cuantas):
        filas.append("| %s | %s | %d | %d | %d (%.1f %%) |" % (f, hay.get(f, "no"), sum(f in j.familias for j in juegos),
                                                            sum(f == j.principal for j in juegos), todas, 100 * todas / len(juegos)))
    return "\n".join(filas)


def tabla_placas(juegos, hay, del_repo, cuantas=15):
    """`del_repo`: {archivo de MAME: cuántos juegos suyos hay}."""
    filas = ["| Archivo de MAME | Juegos | Con sus CPU ya en el repo | De esos, llevan dos de la principal | Dados de alta |", "|---|---|---|---|---|"]
    por_archivo = collections.defaultdict(list)
    for j in juegos:
        por_archivo[j.archivo].append(j)
    listos = {a: [j for j in js if j.familias <= set(hay)] for a, js in por_archivo.items()}
    for a in sorted(por_archivo, key=lambda a: (-len(listos[a]), a))[:cuantas]:
        filas.append("| `%s` | %d | %d | %d | %s |" % (a, len(por_archivo[a]), len(listos[a]), sum(j.repite for j in listos[a]), del_repo.get(a) or "-"))
    return "\n".join(filas)


def poner(texto, nombre, tabla):
    """`texto` con la tabla entre <!-- nombre --> y <!-- /nombre -->."""
    abre, cierra = "<!-- %s -->\n" % nombre, "\n<!-- /%s -->" % nombre
    if texto.count(abre) != 1 or texto.count(cierra) != 1 or texto.index(abre) > texto.index(cierra):
        raise comun.ErrorHerramienta("docs/FAMILIAS.md no tiene las marcas de «%s»" % nombre)
    return texto[:texto.index(abre) + len(abre)] + tabla + texto[texto.index(cierra):]


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--mame", help="el ejecutable de MAME; si no, MAME_EXE o el PATH")
    ap.add_argument("--xml", help="un `mame -listxml` guardado")
    ap.add_argument("--escribir", action="store_true", help="pone las tablas en docs/FAMILIAS.md")
    args = ap.parse_args(argv)
    try:
        if args.xml:
            with open(args.xml, "rb") as f:
                juegos = leer(f)
        else:
            with subprocess.Popen([comun.encontrar_mame(args.mame), "-listxml"], stdout=subprocess.PIPE) as p:
                juegos = leer(p.stdout)
        if not juegos:
            raise comun.ErrorHerramienta("no hay ningún juego en ese listado")
        hay = en_el_repo()
        total = "%d juegos; %d con todas sus CPU en el repo y, de esos, %d con dos o más de la principal." % (
            len(juegos), sum(j.familias <= set(hay) for j in juegos), sum(j.familias <= set(hay) and j.repite for j in juegos))
        tablas = (("total", total), ("cpu", tabla_cpu(juegos, hay)),
                  ("placas", tabla_placas(juegos, hay, collections.Counter(j.driver for j in nuevo_juego.juegos_del_repo()))))
        if not args.escribir:
            print("\n\n".join(t for _, t in tablas))
            return 0
        with open(GUIA, encoding="utf-8", newline="") as f:
            texto = f.read()
        for nombre, tabla in tablas:
            texto = poner(texto, nombre, tabla)
        with open(GUIA, "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)
        print("docs/FAMILIAS.md: %s" % total)
        return 0
    except (comun.ErrorHerramienta, OSError, ET.ParseError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 2


if __name__ == "__main__":
    comun.configurar_salida()
    sys.exit(main())
