"""Qué cables de una ROM van cruzados, comparando lo que hay grabado con lo que ve MAME. Es la cuenta al revés de `enderezar`, de
src/pac_load.c, y no lee nada de MAME: solo mira los dos lados.

Cada respuesta es un PacCables (src/pac_juego.h) como tupla: (orden, elige, bits, fila):

  orden   de qué byte de su grupo sale cada uno; () si las direcciones van derechas
  elige   qué bits de la dirección escogen una forma de cruzar los datos; () si siempre es la misma
  bits    cada forma: (de qué bit sale cada uno, máscara de los que van invertidos)
  fila    cuál de `bits` toca con cada combinación de `elige`
"""
import itertools

DERECHOS = (tuple(range(8)), 0)
IGUALES = ((), (), (DERECHOS,), (0,))
GRUPOS = (1, 2, 4, 8, 16, 32, 64)
MAX_ELIGE, MAX_BITS = 6, 8                              # lo que cabe en PacCables
MINIMO = 0x400                                          # un tramo más corto no dice qué cables lleva
UNOS = bytes(bin(i).count("1") for i in range(256))


def enderezar(crudo, desde, cables):
    """Lo que ve la placa de unos bytes grabados que empiezan en esa dirección de la región: lo mismo que hace pac_load.c."""
    orden, elige, bits, fila = cables
    grupo = len(orden) or 1
    tablas = [bytes(sum((v >> b & 1) << k for k, b in enumerate(de)) ^ inv for v in range(256)) for de, inv in bits]
    res = bytearray(len(crudo))
    for i in range(len(crudo)):
        de = i - i % grupo + orden[i % grupo] if orden else i
        cual = sum(((desde + i) >> b & 1) << k for k, b in enumerate(elige))
        res[i] = tablas[fila[cual]][crudo[de]]
    return bytes(res)


def _bits(crudo, visto, sitios):
    """(de, invertidos) que explica todos esos (byte grabado, byte visto), o None. Si hay varias, la que menos cambia."""
    columnas = lambda datos: [sum(1 << n for n, v in enumerate(datos) if v >> b & 1) for b in range(8)]
    e, s = columnas([crudo[a] for a, _ in sitios]), columnas([visto[b] for _, b in sitios])
    todo = (1 << len(sitios)) - 1
    pueden = []
    for o in range(8):
        cs = [(b, x) for x in (0, 1) for b in range(8) if s[o] == (e[b] ^ (todo if x else 0))]
        if not cs:
            return None
        pueden.append(sorted(cs, key=lambda c: (c[1], c[0] != o)))
    de = _repartir([[b for b, _ in cs] for cs in pueden])
    if not de:
        return None
    return tuple(de), sum(next(x for b, x in pueden[o] if b == de[o]) << o for o in range(8))


def _repartir(pueden):
    """Uno distinto para cada sitio, prefiriendo el primero de cada lista, o None."""
    dueno = {}

    def buscar(o, vistos):
        for b in pueden[o]:
            if b not in vistos:
                vistos.add(b)
                if b not in dueno or buscar(dueno[b], vistos):
                    dueno[b] = o
                    return True
        return False
    for o in sorted(range(len(pueden)), key=lambda o: len(pueden[o])):
        if not buscar(o, set()):
            return None
    de = {o: b for b, o in dueno.items()}
    return [de[o] for o in range(len(pueden))]


def _por_grupos(crudo, visto):
    """Las direcciones cruzadas dentro de cada grupo, y los datos siempre de la misma forma."""
    n = len(crudo)
    for grupo in GRUPOS[1:]:
        # Cruzar los datos no cambia cuántos unos tiene cada byte: con eso se sabe de qué byte del grupo sale cada uno
        e = [crudo[g::grupo].translate(UNOS) for g in range(grupo)]
        s = [visto[g::grupo].translate(UNOS) for g in range(grupo)]
        orden = _repartir([sorted((i for i in range(grupo) if e[i] == s[g]), key=lambda i: i != g) for g in range(grupo)])
        if not orden:
            continue
        bits = _bits(crudo, visto, [(i - i % grupo + orden[i % grupo], i) for i in range(n)])
        if bits:
            return tuple(orden), (), (bits,), (0,)
    return None


def _por_direccion(crudo, visto, desde, desde_cuantos, hasta_cuantos):
    """Los datos cruzados de varias formas, y unos bits de la dirección (entre tantos y tantos) que dicen cuál toca. Primero, los que menos."""
    n = len(crudo)
    todo = (1 << n) - 1
    columnas = lambda datos: [int("".join("1" if v >> b & 1 else "0" for v in reversed(datos)), 2) for b in range(8)]
    e, s = columnas(crudo), columnas(visto)
    distintos = [[s[o] ^ e[b] for b in range(8)] for o in range(8)]
    linea = {}
    for b in range(n.bit_length() - 1):
        linea[b] = int("".join("1" if (desde + a) >> b & 1 else "0" for a in reversed(range(n))), 2)
    for cuantos in range(desde_cuantos, hasta_cuantos + 1):
        for elige in itertools.combinations(sorted(linea), cuantos):
            formas = []
            for v in range(1 << cuantos):
                aqui = todo
                for k, b in enumerate(elige):
                    aqui &= linea[b] if v >> k & 1 else todo ^ linea[b]
                pueden = [sorted(((b, x) for b in range(8) for x in (0, 1) if distintos[o][b] & aqui == (aqui if x else 0)),
                                 key=lambda c: (c[1], c[0] != o)) for o in range(8)]
                de = all(pueden) and _repartir([[b for b, _ in cs] for cs in pueden])
                if not de:
                    break
                formas.append((tuple(de), sum(next(x for b, x in pueden[o] if b == de[o]) << o for o in range(8))))
            else:
                bits = tuple(dict.fromkeys(formas))
                if len(bits) <= MAX_BITS:
                    return (), elige, bits, tuple(bits.index(f) for f in formas)
    return None


def cables_de(crudo, visto, desde=0):
    """Los de un tramo entero, o None si no hay unos que valgan para todo él."""
    if crudo == visto:
        return IGUALES
    # De lo más simple a lo más raro: los datos siempre igual, las direcciones cruzadas, los datos según la dirección
    for buscar in (lambda: _por_direccion(crudo, visto, desde, 0, 0), lambda: _por_grupos(crudo, visto),
                   lambda: _por_direccion(crudo, visto, desde, 1, MAX_ELIGE)):
        c = buscar()
        if c and enderezar(crudo, desde, c) == visto:
            return c
    return None


def tramos_de(crudo, visto, desde=0):
    """[(desde, tamaño, cables)] de lo que va cruzado, con los menos tramos que haya; None si alguna parte no se entiende."""
    c = cables_de(crudo, visto, desde)
    if c:
        return [] if c == IGUALES else [(desde, len(crudo), c)]
    medio = len(crudo) // 2
    if medio < MINIMO:
        return None
    partes = [tramos_de(crudo[:medio], visto[:medio], desde), tramos_de(crudo[medio:], visto[medio:], desde + medio)]
    if None in partes:
        return None
    return partes[0] + partes[1]


def en_c(nombre, cables):
    """La tabla en C."""
    orden, elige, bits, fila = cables
    lista = lambda v: "{ %s }" % ", ".join(str(x) for x in v)
    campos = []
    if orden:
        campos += [".grupo = %d" % len(orden), ".orden = %s" % lista(orden)]
    if elige:
        campos += [".n_elige = %d, .elige = %s" % (len(elige), lista(elige)), ".fila = %s" % lista(fila)]
    formas = ["{ .de = %s%s }" % (lista(de), ", .al_reves = 0x%02X" % inv if inv else "") for de, inv in bits]
    campos.append(".bits = { %s }" % ",\n              ".join(formas))
    return "static const PacCables %s = {\n    %s\n};" % (nombre, ",\n    ".join(campos))
