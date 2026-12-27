#!/usr/bin/env python3
"""Los interruptores DIP de un juego: de `mame -listxml` a la tabla de su ficha.md, y de vuelta.

    python tools/alta/dips.py [--mame RUTA] JUEGO...     escribe en juegos/<id>/ficha.md los de cada set, en lugar de los que tenga

ficha_desde_mame.py los pone en una ficha nueva, validar_juego.py los compara con MAME y placas/comun/tools/sets_desde_ficha.py saca de ahí
los que muestra el menú de la ventana. En la ficha van todos, también los que no hacen nada.
"""
import argparse
import os
import re
import sys
from collections import namedtuple

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# valores: ((bits, nombre, 1 si es el de fábrica), ...), en el orden de MAME. solo_si: (banco, máscara, bits) o None: con otros bits ahí, el
# interruptor es otra cosa
Dip = namedtuple("Dip", "banco mascara nombre valores solo_si")

SIN = "- Interruptores DIP: ninguno según MAME"        # el resto del renglón puede decir más: se respeta
NINGUNO = SIN + " (los ajustes viven en la EEPROM o no existen)."
TITULO = "- Interruptores DIP, como los da MAME (los bits, como los lee el juego en su banco; `*`, el de fábrica):"
COLUMNAS = ("  | Banco | Máscara | Interruptor | Valores | Solo si |", "  |---|---|---|---|---|")
_RE_FILA = re.compile(r"^  \| (\w+) \| ([0-9A-F]{2}) \| (.+?) \| (.+?) \| (?:-|(\w+) ([0-9A-F]{2}) = ([0-9A-F]{2})) \|$")
_RE_VALOR = re.compile(r"^([0-9A-F]{2})(\*?) (.+)$")
_RE_SETS = re.compile(r"^  (`\w+`(?:, `\w+`)*):$")


class ErrorDips(Exception):
    pass


def _condicion(e):
    """La <condition> de un <dipswitch> o de un <dipvalue>, o None."""
    c = e.find("condition")
    if c is None:
        return None
    if c.get("relation") != "eq":
        raise ErrorDips("una condición de MAME que no es «eq»: %s" % c.get("relation"))
    return c.get("tag"), int(c.get("mask")), int(c.get("value"))


def de_xml(maquina):
    """[Dip] de una <machine>. Si los valores de uno dependen de otro interruptor, sale una fila por cada caso."""
    res = []
    for d in maquina.findall("dipswitch"):
        valores = [(int(v.get("value")), v.get("name"), int(v.get("default") == "yes"), _condicion(v)) for v in d.findall("dipvalue")]
        casos = list(dict.fromkeys(c for *_, c in valores if c))
        propia = _condicion(d)
        if casos and propia:
            raise ErrorDips("%s: una condición en el interruptor y otra en sus valores" % d.get("name"))
        for caso in casos or [propia]:
            suyos = tuple((bits, nombre, fabrica) for bits, nombre, fabrica, c in valores if not c or c == caso)
            res.append(Dip(d.get("tag"), int(d.get("mask")), d.get("name"), suyos, caso))
    return res


def a_texto(por_set):
    """El renglón de la ficha con los interruptores de {set: [Dip]}: una tabla por cada grupo de sets que los tiene iguales."""
    grupos = {}
    for s, dips in por_set.items():
        grupos.setdefault(tuple(dips), []).append(s)
    if not any(grupos):
        return NINGUNO
    out = [TITULO]
    for dips, sets in grupos.items():
        out += ["", "  %s:" % ", ".join("`%s`" % s for s in sets), ""]
        if not dips:
            out.append("  ninguno.")
            continue
        out += COLUMNAS
        for d in dips:
            valores = "; ".join("%02X%s %s" % (bits, "*" if fabrica else "", nombre) for bits, nombre, fabrica in d.valores)
            if "|" in d.nombre + valores or any(";" in nombre for _, nombre, _ in d.valores):
                raise ErrorDips("%s: un nombre con «|» o «;» no cabe en la tabla" % d.nombre)
            out.append("  | %s | %02X | %s | %s | %s |" % (d.banco, d.mascara, d.nombre, valores, "%s %02X = %02X" % d.solo_si if d.solo_si else "-"))
    return "\n".join(out)


def de_ficha(almacenamiento):
    """{set: [Dip]} del campo «Almacenamiento», o None si no trae las tablas."""
    lineas = almacenamiento.splitlines()
    if any(l.startswith(SIN) for l in lineas):
        return {}
    if TITULO not in lineas:
        return None
    res, sets = {}, []
    for linea in lineas[lineas.index(TITULO) + 1:]:
        if linea.startswith("- "):
            break
        m = _RE_SETS.match(linea)
        if m:
            sets = re.findall(r"\w+", m.group(1))
            res.update({s: [] for s in sets})
            continue
        if not linea.startswith("  | ") or linea == COLUMNAS[0]:
            continue
        m = _RE_FILA.match(linea)
        valores = [_RE_VALOR.match(v) for v in m.group(4).split("; ")] if m else [None]
        if not all(valores) or not sets:
            raise ErrorDips("fila de interruptores mal formada: %s" % linea.strip())
        dip = Dip(m.group(1), int(m.group(2), 16), m.group(3), tuple((int(v.group(1), 16), v.group(3), int(bool(v.group(2)))) for v in valores),
                  (m.group(5), int(m.group(6), 16), int(m.group(7), 16)) if m.group(5) else None)
        for s in sets:
            res[s].append(dip)
    return res


def poner_en_ficha(texto, por_set):
    """La ficha con esas tablas en lugar de lo que diga de los interruptores: las tablas de antes, o la lista de nombres de las fichas viejas."""
    lineas = texto.split("\n")
    desde = [i for i, l in enumerate(lineas) if l.startswith("- Interruptores DIP")]
    if len(desde) != 1:
        raise ErrorDips("la ficha tiene %d renglones «- Interruptores DIP», y tiene que haber uno" % len(desde))
    if not any(por_set.values()) and lineas[desde[0]].startswith(SIN):
        return texto
    fin = desde[0] + 1
    while fin < len(lineas) and (lineas[fin].startswith("  ") or (not lineas[fin] and fin + 1 < len(lineas) and lineas[fin + 1].startswith("  "))):
        fin += 1
    return "\n".join(lineas[:desde[0]] + a_texto(por_set).split("\n") + lineas[fin:])


def main(argv=None):
    import comun
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Escribe en la ficha los interruptores DIP que da `mame -listxml`.")
    ap.add_argument("juegos", nargs="+")
    ap.add_argument("--mame", help="ruta del ejecutable de MAME (o variable MAME_EXE, o `mame` en el PATH)")
    args = ap.parse_args(argv)
    try:
        mame = comun.encontrar_mame(args.mame)
        for juego in args.juegos:
            ruta = os.path.join(RAIZ, "juegos", juego, "ficha.md")
            with open(ruta, encoding="utf-8", newline="") as f:
                texto = f.read()
            sets = list(comun.parsear_ficha(texto)[2])
            _, maquinas = comun.leer_xml(comun.mame_listxml(mame, sets))
            de_mame = {m.nombre: m.dips for m in maquinas}
            nuevo = poner_en_ficha(texto, {s: de_mame[s] for s in sets})
            with open(ruta, "w", encoding="utf-8", newline="") as f:
                f.write(nuevo)
            print("%s: %d sets" % (juego, len(sets)))
    except (ErrorDips, comun.ErrorHerramienta, OSError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
