#!/usr/bin/env python3
"""Oráculo: lee, valida y compara volcados por cuadro (formato v1, docs/ORACULO.md).

Uso:
  oraculo.py comparar A B [--json]    primer cuadro y primera región que difieren entre dos volcados
  oraculo.py validar ARCHIVO          comprueba que el archivo cumple el formato v1
  oraculo.py huella ARCHIVO           SHA-256 de los registros (sin cabecera ni pie)
  oraculo.py legado ARCHIVO [-o OUT]  escribe un volcado v1 de Simpsons en el formato anterior (byte a byte)
  oraculo.py importar ARCHIVO -o OUT  pasa un volcado anterior de Simpsons al formato v1
  oraculo.py audio REF.wav OTRO.wav   compara dos grabaciones de audio (necesita numpy; scipy es opcional)
  oraculo.py imagenes REF OTRA [--cada N] [--primero P] [--n N] [--json] [--diff CARPETA]
                                      compara píxel a píxel las capturas de dos carpetas (la de MAME: 0000.png, 0001.png...;
                                      la propia: cuadro_<P + j * N>.png)

Solo usa la biblioteca estándar de Python 3.8 o superior, salvo `audio`. Códigos de salida: 0 iguales,
1 hay diferencias, 2 error o volcados incomparables.
"""
import argparse
import hashlib
import json
import os
import re
import struct
import sys
import zlib
from collections import deque, namedtuple

FORMATO = 1
ALGORITMOS = ("fnv1a32", "adler32")
CLAVES_REPETIBLES = ("region", "observa", "entrada", "nota")

_RE_ID = re.compile(r"^[a-z][a-z0-9_]*$")
_RE_SET = re.compile(r"^[a-z0-9][a-z0-9_]*$")          # un set de MAME puede empezar con cifra (1941)
_RE_HEX = re.compile(r"^[0-9a-fA-F]{1,8}$")
_RE_HASH = re.compile(r"^[0-9a-fA-F]{8}$")
_RE_NUM = re.compile(r"^[0-9]+$")

Region = namedtuple("Region", "nombre fuente dir tam")
Observa = namedtuple("Observa", "tipo fuente desde hasta primeras")
# valor y ancho son None cuando no se registraron ("-")
Evento = namedtuple("Evento", "tipo cuadro fuente dir valor ancho linea")


class ErrorFormato(Exception):
    """El archivo no cumple el formato; el mensaje lleva la ruta y la línea."""


class Volcado:
    """Un volcado v1 ya leído."""

    def __init__(self, ruta):
        self.ruta = str(ruta)
        self.meta = []          # (clave, [valores]) en el orden del archivo
        self.juego = None
        self.set = None
        self.emisor = None      # [valores]
        self.irq = None         # (fuente, manejador o None)
        self.hash = None
        self.regiones = []      # [Region]
        self.observas = []      # [Observa]
        self.fin = None         # (cuadros, fotogramas)
        self.hashes = {}        # cuadro -> [hash, ...] (enteros, en el orden de las regiones)
        self.registros = []     # texto de cada registro, sin saltos de línea (para `huella`)
        self.eventos = []       # [Evento] en el orden del archivo
        self.cuadro_max = 0     # el mayor cuadro visto en un registro

    # -- lectura -----------------------------------------------------------------------------------------------
    @classmethod
    def leer(cls, ruta):
        v = cls(ruta)
        with open(ruta, encoding="utf-8", errors="replace", newline=None) as f:
            v._leer(f)
        return v

    def _err(self, n, msg):
        raise ErrorFormato("%s:%d: %s" % (self.ruta, n, msg))

    def _leer(self, f):
        en_registros = False
        ultimo_cuadro = 0
        ultimo_h = 0
        for n, linea in enumerate(f, 1):
            linea = linea.rstrip("\r\n")
            if not linea.strip():
                continue
            if not self.meta and linea.split() != ["#", "oraculo", str(FORMATO)]:
                self._err(n, "no es un volcado v1: la primera línea debe ser «# oraculo 1»")
            if linea.startswith("#"):
                self._meta(n, linea, en_registros)
                continue
            if self.fin is not None:
                self._err(n, "hay registros después del pie «# fin»")
            en_registros = True
            cuadro = self._registro(n, linea)
            if cuadro < ultimo_cuadro:    # el número de cuadro no decrece
                self._err(n, "el cuadro %d es menor que el anterior (%d)" % (cuadro, ultimo_cuadro))
            ultimo_cuadro = cuadro
            if linea[0] == "H":
                if cuadro <= ultimo_h:
                    self._err(n, "H del cuadro %d repetido o fuera de orden" % cuadro)
                ultimo_h = cuadro
        if not self.meta:
            raise ErrorFormato("%s: archivo vacío" % self.ruta)
        self._comprobar_cabecera()

    def _meta(self, n, linea, en_registros):
        partes = linea[1:].split()
        if not partes:
            return
        clave, valores = partes[0], partes[1:]
        if en_registros and clave in ("juego", "set", "emisor", "irq", "hash", "region", "observa", "oraculo"):
            self._err(n, "la clave «%s» va en la cabecera, antes del primer registro" % clave)
        self.meta.append((clave, valores))
        if clave == "oraculo":
            return
        if clave in ("juego", "set"):
            if len(valores) != 1 or not _RE_SET.match(valores[0]):
                self._err(n, "«%s» lleva un id (minúsculas, cifras y _)" % clave)
            if getattr(self, clave) is not None:
                self._err(n, "«%s» repetida" % clave)
            setattr(self, clave, valores[0])
        elif clave == "emisor":
            if not valores or valores[0] not in ("mame", "recomp"):
                self._err(n, "«emisor» empieza por mame o recomp")
            self.emisor = valores
        elif clave == "irq":
            if not valores or not _RE_ID.match(valores[0]) or len(valores) > 2 or \
                    (len(valores) == 2 and not _RE_HEX.match(valores[1])):
                self._err(n, "«irq» lleva una fuente y, si acaso, la dirección del manejador en hexadecimal")
            self.irq = (valores[0], int(valores[1], 16) if len(valores) == 2 else None)
        elif clave == "hash":
            if len(valores) != 1 or valores[0] not in ALGORITMOS:
                self._err(n, "«hash» debe ser uno de: %s" % ", ".join(ALGORITMOS))
            if self.hash is not None:
                self._err(n, "«hash» repetida")
            self.hash = valores[0]
        elif clave == "region":
            if len(valores) != 4 or not _RE_ID.match(valores[0]) or not _RE_ID.match(valores[1]) or \
                    not _RE_HEX.match(valores[2]) or not _RE_HEX.match(valores[3]):
                self._err(n, "«region» lleva: nombre fuente dirección tamaño (hexadecimal)")
            r = Region(valores[0], valores[1], int(valores[2], 16), int(valores[3], 16))
            if any(x.nombre == r.nombre for x in self.regiones):
                self._err(n, "región «%s» repetida" % r.nombre)
            self.regiones.append(r)
        elif clave == "observa":
            self._observa(n, valores)
        elif clave == "fin":
            if len(valores) != 4 or valores[0] != "cuadros" or valores[2] != "fotogramas" or \
                    not _RE_NUM.match(valores[1]) or not _RE_NUM.match(valores[3]):
                self._err(n, "el pie es «# fin cuadros N fotogramas M»")
            if self.fin is not None:
                self._err(n, "pie repetido")
            self.fin = (int(valores[1]), int(valores[3]))

    def _observa(self, n, valores):
        if len(valores) not in (4, 6) or valores[0] not in ("W", "R") or not _RE_ID.match(valores[1]) or \
                not _RE_HEX.match(valores[2]) or not _RE_HEX.match(valores[3]):
            self._err(n, "«observa» lleva: W|R fuente desde hasta [primeras N]")
        primeras = None
        if len(valores) == 6:
            if valores[4] != "primeras" or not _RE_NUM.match(valores[5]):
                self._err(n, "«observa» admite al final «primeras N»")
            primeras = int(valores[5])
        o = Observa(valores[0], valores[1], int(valores[2], 16), int(valores[3], 16), primeras)
        if o.desde > o.hasta:
            self._err(n, "«observa»: desde es mayor que hasta")
        for x in self.observas:
            if x.tipo == o.tipo and x.fuente == o.fuente and not (o.hasta < x.desde or o.desde > x.hasta):
                self._err(n, "«observa» se solapa con otra de la misma fuente y tipo")
        self.observas.append(o)

    def _registro(self, n, linea):
        p = linea.split()
        tipo = p[0]
        if tipo == "H":
            if len(p) < 3 or not _RE_NUM.match(p[1]):
                self._err(n, "H lleva: cuadro y al menos un hash")
            if len(p) - 2 != len(self.regiones):
                self._err(n, "H tiene %d hashes y la cabecera declara %d regiones" % (len(p) - 2, len(self.regiones)))
            if self.hash is None:
                self._err(n, "hay H pero la cabecera no declara «hash»")
            for h in p[2:]:
                if not _RE_HASH.match(h):
                    self._err(n, "hash «%s»: deben ser 8 dígitos hexadecimales" % h)
            cuadro = int(p[1])
            self.hashes[cuadro] = [int(h, 16) for h in p[2:]]
        elif tipo in ("W", "R"):
            if len(p) != 5 or not _RE_NUM.match(p[1]) or not _RE_ID.match(p[2]) or not _RE_HEX.match(p[3]):
                self._err(n, "%s lleva: cuadro fuente dirección valor" % tipo)
            if p[4] == "-":
                valor, ancho = None, None
            elif _RE_HEX.match(p[4]) and len(p[4]) in (2, 4, 8):
                valor, ancho = int(p[4], 16), len(p[4]) // 2
            else:
                self._err(n, "valor «%s»: 2, 4 u 8 dígitos hexadecimales, o «-»" % p[4])
            cuadro = int(p[1])
            e = Evento(tipo, cuadro, p[2], int(p[3], 16), valor, ancho, n)
            if self._observa_de(e) is None:
                self._err(n, "el evento %s %s %s no cae en ninguna «observa» de la cabecera" % (tipo, p[2], p[3]))
            self.eventos.append(e)
        else:
            self._err(n, "registro desconocido «%s»" % tipo)
        if cuadro > self.cuadro_max:
            self.cuadro_max = cuadro
        self.registros.append(linea)
        return cuadro

    def _observa_de(self, e):
        for o in self.observas:
            if o.tipo == e.tipo and o.fuente == e.fuente and o.desde <= e.dir <= o.hasta:
                return o
        return None

    def _comprobar_cabecera(self):
        for obligatoria, valor in (("juego", self.juego), ("emisor", self.emisor)):
            if valor is None:
                raise ErrorFormato("%s: falta la clave «%s» en la cabecera" % (self.ruta, obligatoria))
        if self.hashes and not self.regiones:
            raise ErrorFormato("%s: hay H pero no hay regiones declaradas" % self.ruta)

    # -- propiedades -------------------------------------------------------------------------------------------
    @property
    def completo(self):
        return self.fin is not None

    def ultimo_cuadro(self):
        """Último cuadro completo: el del pie, o el penúltimo visto si falta el pie."""
        if self.fin is not None:
            return self.fin[0]
        return max(self.cuadro_max - 1, 0)

    def etiqueta(self):
        em = " ".join(self.emisor) if self.emisor else "?"
        return "%s [%s]" % (self.ruta, em)


# -- hashes (para quien quiera verificar un emisor con bytes reales) ----------------------------------------------
def fnv1a32(datos):
    h = 0x811C9DC5
    for b in datos:
        h = ((h ^ b) * 0x01000193) & 0xFFFFFFFF
    return h


def adler32(datos):
    a, b = 1, 0
    for x in datos:
        a = (a + x) % 65521
        b = (b + a) % 65521
    return (b << 16) | a


HASHES = {"fnv1a32": fnv1a32, "adler32": adler32}


# -- comparación --------------------------------------------------------------------------------------------------
def _fmt_evento(e):
    if e is None:
        return "<no hay más eventos>"
    if e.valor is None:
        return "cuadro %d, %s %05x, valor sin registrar" % (e.cuadro, e.fuente, e.dir)
    return "cuadro %d, %s %05x = %0*x" % (e.cuadro, e.fuente, e.dir, e.ancho * 2, e.valor)


def _eventos_iguales(x, y):
    if x.cuadro != y.cuadro or x.dir != y.dir:
        return False
    if x.valor is None or y.valor is None:
        return True
    return x.valor == y.valor and x.ancho == y.ancho


def _flujos(v, limite):
    """Eventos hasta `limite`, agrupados por observación."""
    flujos = {}
    for o in v.observas:
        flujos[o[:4]] = []
    for e in v.eventos:
        if e.cuadro > limite:
            continue
        o = v._observa_de(e)
        flujos[o[:4]].append(e)
    return flujos


def _comparar_eventos(la, lb):
    """(cuántos difieren, el primero que difiere: su índice y los dos) de dos listas de eventos del mismo flujo."""
    primera, distintos = None, 0
    for i in range(max(len(la), len(lb))):
        x = la[i] if i < len(la) else None
        y = lb[i] if i < len(lb) else None
        if x is None or y is None or not _eventos_iguales(x, y):
            distintos += 1
            if primera is None:
                primera = (i, x, y)
    return distintos, primera


def comparar(a, b, comparados=None):
    """Compara dos Volcado. Devuelve un diccionario con el resultado (ver `informe`). `comparados`: los flujos que ya se compararon al leerlos,
    {flujo: (eventos de A, eventos de B, distintos, el primero que difiere)}."""
    r = {"a": a.etiqueta(), "b": b.etiqueta(), "avisos": [], "errores": [], "regiones": [], "flujos": [],
         "cuadros_comunes": 0, "cuadros_iguales": 0, "primer_cuadro_distinto": None, "primera": None}
    if a.juego != b.juego:
        r["errores"].append("los volcados son de juegos distintos (%s y %s)" % (a.juego, b.juego))
    elif a.set and b.set and a.set != b.set:
        r["avisos"].append("los sets de MAME difieren (%s y %s)" % (a.set, b.set))
    for v in (a, b):
        if not v.completo:
            r["avisos"].append("%s no tiene pie «# fin»: incompleto, se compara hasta el cuadro %d" %
                               (v.ruta, v.ultimo_cuadro()))
    limite = min(a.ultimo_cuadro(), b.ultimo_cuadro())
    r["limite"] = limite
    for v, otro in ((a, b), (b, a)):
        if v.fin and otro.fin and v.fin[0] > otro.fin[0]:
            r["avisos"].append("%s llega al cuadro %d y %s al %d: solo se compara hasta el %d" %
                               (v.ruta, v.fin[0], otro.ruta, otro.fin[0], limite))
            break
    r["fotogramas"] = {"a": a.fin[1] if a.fin else None, "b": b.fin[1] if b.fin else None}
    hallazgos = []    # (cuadro, prioridad, descripción); prioridad 0 = hash, 1 = evento

    # Hashes
    if a.hashes and b.hashes:
        if a.hash != b.hash:
            r["avisos"].append("algoritmos de hash distintos (%s y %s): no se comparan los H" % (a.hash, b.hash))
        else:
            comunes = [x for x in a.regiones if x in b.regiones]
            for x in a.regiones:
                if x not in comunes and any(y.nombre == x.nombre for y in b.regiones):
                    r["avisos"].append("la región «%s» difiere en fuente, dirección o tamaño: no se compara" % x.nombre)
            for x in a.regiones:
                if x not in comunes and not any(y.nombre == x.nombre for y in b.regiones):
                    r["avisos"].append("la región «%s» solo está en %s" % (x.nombre, a.ruta))
            for y in b.regiones:
                if y not in comunes and not any(x.nombre == y.nombre for x in a.regiones):
                    r["avisos"].append("la región «%s» solo está en %s" % (y.nombre, b.ruta))
            if not comunes:
                r["errores"].append("no hay regiones comunes: los H no se pueden comparar")
            else:
                ia = [a.regiones.index(x) for x in comunes]
                ib = [b.regiones.index(x) for x in comunes]
                info = [{"region": x.nombre, "primer_cuadro": None, "distintos": 0} for x in comunes]
                frames = sorted(f for f in set(a.hashes) & set(b.hashes) if f <= limite)
                iguales = 0
                for f in frames:
                    ha, hb = a.hashes[f], b.hashes[f]
                    dif = [k for k in range(len(comunes)) if ha[ia[k]] != hb[ib[k]]]
                    if not dif:
                        iguales += 1
                        continue
                    for k in dif:
                        info[k]["distintos"] += 1
                        if info[k]["primer_cuadro"] is None:
                            info[k]["primer_cuadro"] = f
                    if r["primer_cuadro_distinto"] is None:
                        r["primer_cuadro_distinto"] = f
                        det = ", ".join("%s (A %08x, B %08x)" % (comunes[k].nombre, ha[ia[k]], hb[ib[k]]) for k in dif)
                        hallazgos.append((f, 0, "hash de la región %s" % det))
                r["regiones"] = info
                r["cuadros_comunes"] = len(frames)
                r["cuadros_iguales"] = iguales
    elif a.hashes or b.hashes:
        r["avisos"].append("solo uno de los volcados tiene H: no se comparan los hashes")

    # Eventos
    fa, fb = _flujos(a, limite), _flujos(b, limite)
    for clave in sorted(set(fa) | set(fb)):
        tipo, fuente, desde, hasta = clave
        nombre = "%s %s %x-%x" % (tipo, fuente, desde, hasta) if desde != hasta else "%s %s %x" % (tipo, fuente, desde)
        if clave not in fa or clave not in fb:
            r["avisos"].append("el flujo %s solo está en %s: no se compara" % (nombre, a.ruta if clave in fa else b.ruta))
            continue
        if comparados is not None:
            na, nb, distintos, primera = comparados[clave]
        else:
            la, lb = fa[clave], fb[clave]
            lims = [o.primeras for v in (a, b) for o in v.observas if o[:4] == clave and o.primeras is not None]
            if lims:
                la, lb = la[:min(lims)], lb[:min(lims)]
            na, nb = len(la), len(lb)
            distintos, primera = _comparar_eventos(la, lb)
        flujo = {"flujo": nombre, "eventos_a": na, "eventos_b": nb, "distintos": distintos,
                 "primera": None}
        if primera:
            i, x, y = primera
            cuadro = min(e.cuadro for e in (x, y) if e is not None)
            flujo["primera"] = {"indice": i + 1, "cuadro": cuadro, "a": _fmt_evento(x), "b": _fmt_evento(y)}
            hallazgos.append((cuadro, 1, "flujo %s, evento %d: A [%s] / B [%s]" % (nombre, i + 1, _fmt_evento(x),
                                                                                    _fmt_evento(y))))
        r["flujos"].append(flujo)

    if hallazgos:
        hallazgos.sort(key=lambda h: (h[0], h[1]))
        r["primera"] = {"cuadro": hallazgos[0][0], "que": hallazgos[0][2]}
    r["iguales"] = not hallazgos and not r["errores"]
    return r


class _DePaso(Volcado):
    """Un volcado que se lee poco a poco y no guarda sus eventos: los de una partida larga no caben en la memoria."""

    def abrir(self, f):
        """Lee la cabecera y el pie. Falso si no tiene pie: entonces no se sabe hasta qué cuadro comparar."""
        f.seek(0, os.SEEK_END)
        f.seek(max(0, f.tell() - 400))
        pie = f.read().decode("utf-8", "replace").rstrip().rpartition("\n")[2]
        f.seek(0)
        self.f, self.n, self.pendiente, self.conocidos, self.ultimo, self.ultimo_h = f, 0, None, {}, 0, 0
        for linea in f:
            self.n += 1
            linea = linea.decode("utf-8", "replace")
            if self.n == 1 and linea.split() != ["#", "oraculo", str(FORMATO)]:
                return False
            if linea[:1] != "#":
                self.pendiente = linea
                break
            self._meta(self.n, linea, False)
        if self.fin or pie.split()[:2] != ["#", "fin"]:
            return False
        self._meta(self.n, pie, True)
        self._comprobar_cabecera()
        return True

    def cuadro_siguiente(self, limite):
        """(cuadro, [(flujo, evento)]) del cuadro que toca, o None al acabar. El evento es el de la primera vez que salió: su cuadro puede ser otro.
        Los hashes se quedan en `hashes`."""
        res, cuadro = [], None
        while self.pendiente:
            linea = self.pendiente
            tipo, _, resto = linea.partition(" ")
            numero, _, resto = resto.partition(" ")
            if tipo[:1] == "#" or not linea.strip():
                linea = None
            else:
                conocido = self.conocidos.get((tipo, resto))
                if conocido is None or not _RE_NUM.match(numero):
                    # La primera vez que sale, se valida como al leerlo entero
                    este = self._registro(self.n, linea.rstrip("\r\n"))
                    self.registros.clear()
                    if self.eventos:
                        e = self.eventos.pop()
                        conocido = self.conocidos[tipo, resto] = (self._observa_de(e)[:4], e)
                else:
                    este = int(numero)
                if cuadro is None:
                    cuadro = este
                elif este != cuadro:
                    break
                if este < self.ultimo:
                    self._err(self.n, "el cuadro %d es menor que el anterior (%d)" % (este, self.ultimo))
                self.ultimo = este
                if conocido:
                    if este <= limite:
                        res.append(conocido)
                elif este <= self.ultimo_h:
                    self._err(self.n, "H del cuadro %d repetido o fuera de orden" % este)
                else:
                    self.ultimo_h = este
            siguiente = self.f.readline().decode("utf-8", "replace")
            if linea is None and siguiente.strip() and siguiente[0] != "#":
                self._err(self.n + 1, "hay registros después del pie «# fin»")
            self.pendiente, self.n = siguiente, self.n + 1
        return None if cuadro is None else (cuadro, res)


def _comparar_de_paso(ruta_a, ruta_b):
    """Lo mismo que `comparar`, emparejando los eventos de cada flujo al leerlos. None si a alguno le falta el pie: se comparan como siempre."""
    a, b = _DePaso(ruta_a), _DePaso(ruta_b)
    with open(ruta_a, "rb") as fa, open(ruta_b, "rb") as fb:
        if not a.abrir(fa) or not b.abrir(fb):
            return None
        if a.observas == b.observas:
            b.conocidos = a.conocidos           # así, si los dos escriben lo mismo, es el mismo objeto
        limite = min(a.ultimo_cuadro(), b.ultimo_cuadro())
        flujos = {}             # {flujo: [los que esperan pareja de A, los de B, cuántos de A, de B, distintos, el primero, primeras]}
        for o in a.observas + b.observas:
            x = flujos.setdefault(o[:4], [deque(), deque(), 0, 0, 0, None, None])
            if o.primeras is not None:
                x[6] = o.primeras if x[6] is None else min(x[6], o.primeras)
        quedan = [a, b]
        while quedan:
            for v in list(quedan):
                cuadro, eventos = v.cuadro_siguiente(limite) or (None, None)
                if eventos is None:
                    quedan.remove(v)
                    continue
                lado = v is b
                for clave, e in eventos:
                    x = flujos[clave]
                    if x[6] is None or x[2 + lado] < x[6]:
                        x[lado].append((cuadro, e))
                        x[2 + lado] += 1
            for x in flujos.values():
                ea, eb = x[0], x[1]
                while ea and eb:
                    (cp, p), (cq, q) = ea.popleft(), eb.popleft()
                    if cp != cq or (p is not q and not _eventos_iguales(p._replace(cuadro=cp), q._replace(cuadro=cq))):
                        x[4] += 1
                        if x[5] is None:
                            x[5] = (x[2] - len(ea) - 1, p._replace(cuadro=cp), q._replace(cuadro=cq))
        comparados = {}
        for clave, (ea, eb, na, nb, distintos, primera, _) in flujos.items():
            if primera is None and (ea or eb):
                primera = (min(na, nb), *(x[0][1]._replace(cuadro=x[0][0]) if x else None for x in (ea, eb)))
            comparados[clave] = (na, nb, distintos + len(ea) + len(eb), primera)
    return comparar(a, b, comparados)


def comparar_archivos(ruta_a, ruta_b):
    """`comparar` con las rutas de los dos volcados."""
    return _comparar_de_paso(ruta_a, ruta_b) or comparar(Volcado.leer(ruta_a), Volcado.leer(ruta_b))


def informe(r, salida):
    p = lambda s="": print(s, file=salida)
    p("A: %s" % r["a"])
    p("B: %s" % r["b"])
    for e in r["errores"]:
        p("ERROR: %s" % e)
    for av in r["avisos"]:
        p("aviso: %s" % av)
    if r["errores"]:
        return
    p("cuadros comparados: 0 a %d (fotogramas de vídeo, solo informativo: A %s, B %s)" %
      (r["limite"], r["fotogramas"]["a"], r["fotogramas"]["b"]))
    if r["regiones"] or r["cuadros_comunes"]:
        p("Hashes (H): %d cuadros comunes, %d con todos los hashes iguales" % (r["cuadros_comunes"], r["cuadros_iguales"]))
        for g in r["regiones"]:
            if g["distintos"]:
                p("  región %-8s primer cuadro distinto %d, distinta en %d cuadros" %
                  (g["region"], g["primer_cuadro"], g["distintos"]))
            else:
                p("  región %-8s igual en todos" % g["region"])
    for g in r["flujos"]:
        if g["primera"]:
            p("Eventos %s: A %d, B %d; distintos por posición: %d" % (g["flujo"], g["eventos_a"], g["eventos_b"],
                                                                      g["distintos"]))
            pr = g["primera"]
            p("  primera diferencia: evento %d (cuadro %d): A [%s] / B [%s]" % (pr["indice"], pr["cuadro"], pr["a"],
                                                                              pr["b"]))
        else:
            p("Eventos %s: A %d, B %d; iguales" % (g["flujo"], g["eventos_a"], g["eventos_b"]))
    if r["primera"]:
        p("PRIMERA DIVERGENCIA: cuadro %d, %s" % (r["primera"]["cuadro"], r["primera"]["que"]))
    else:
        p("IGUALES: no hay diferencias en lo que se pudo comparar")


# -- formato anterior de Simpsons ---------------------------------------------------------------------------------
_RE_LEG_CAB_MAME = re.compile(r"^# simpsons: IRQ en 0x([0-9A-Fa-f]{4}), hash FNV-1a de 32 bits$")
_RE_LEG_CAB_RECOMP = re.compile(r"^# simpsons \(recompilador\): hash FNV-1a de 32 bits$")
_RE_LEG_PIE = re.compile(r"^# cuadros ([0-9]+), fotogramas ([0-9]+)$")
_RE_LEG_H = re.compile(r"^H ([0-9]+) ([0-9a-f]{8}) ([0-9a-f]{8})$")
_RE_LEG_W = re.compile(r"^W ([0-9]+) ([0-9A-F]{4}) ([0-9A-F]{2})$")
_RE_LEG_I = re.compile(r"^I ([0-9]+)$")


def importar_legado(ruta):
    """Lee un volcado anterior de Simpsons y devuelve las líneas del volcado v1 equivalente."""
    with open(ruta, encoding="utf-8", newline=None) as f:
        lineas = [x.rstrip("\r\n") for x in f]
    if not lineas:
        raise ErrorFormato("%s: archivo vacío" % ruta)
    m = _RE_LEG_CAB_MAME.match(lineas[0])
    if m:
        emisor, irq = "mame", int(m.group(1), 16)
    elif _RE_LEG_CAB_RECOMP.match(lineas[0]):
        emisor, irq = "recomp", None
    else:
        raise ErrorFormato("%s:1: no es un volcado anterior de Simpsons" % ruta)
    out = ["# oraculo 1", "# juego simpsons", "# set simpsons", "# emisor " + emisor]
    if irq is not None:
        out.append("# irq main %04x" % irq)
    out += ["# hash fnv1a32", "# region ram main 4000 2000", "# region zram audio f000 800",
            "# observa W main 1fc6 1fc7", "# observa R main 1fc4 1fc4",
            "# nota importado de un volcado anterior; las lecturas de 1fc4 no traen valor"]
    pie = None
    for n, l in enumerate(lineas[1:], 2):
        if not l.strip():
            continue
        if l.startswith("#"):
            m = _RE_LEG_PIE.match(l)
            if not m:
                raise ErrorFormato("%s:%d: línea de comentario desconocida" % (ruta, n))
            pie = m.groups()
            continue
        if pie is not None:
            raise ErrorFormato("%s:%d: registros después del pie" % (ruta, n))
        m = _RE_LEG_H.match(l)
        if m:
            out.append("H %s %s %s" % m.groups())
            continue
        m = _RE_LEG_W.match(l)
        if m:
            out.append("W %s main %s %s" % (m.group(1), m.group(2).lower(), m.group(3).lower()))
            continue
        m = _RE_LEG_I.match(l)
        if m:
            out.append("R %s main 1fc4 -" % m.group(1))
            continue
        raise ErrorFormato("%s:%d: línea desconocida: %s" % (ruta, n, l))
    if pie is None:
        raise ErrorFormato("%s: falta el pie «# cuadros N, fotogramas M»" % ruta)
    out.append("# fin cuadros %s fotogramas %s" % pie)
    return out


def exportar_legado(v):
    """Escribe, como líneas, el formato anterior de Simpsons de un volcado v1 de Simpsons."""
    if v.juego != "simpsons" or v.hash != "fnv1a32":
        raise ErrorFormato("%s: solo se exporta al formato anterior un volcado de simpsons con fnv1a32" % v.ruta)
    nombres = [r.nombre for r in v.regiones]
    if nombres[:2] != ["ram", "zram"]:
        raise ErrorFormato("%s: las dos primeras regiones deben ser ram y zram" % v.ruta)
    if v.fin is None:
        raise ErrorFormato("%s: sin pie «# fin» no se puede escribir el formato anterior" % v.ruta)
    if v.emisor[0] == "mame":
        if v.irq is None or v.irq[1] is None:
            raise ErrorFormato("%s: un volcado de mame necesita «# irq main DIRECCIÓN» para la cabecera anterior" % v.ruta)
        out = ["# simpsons: IRQ en 0x%04X, hash FNV-1a de 32 bits" % v.irq[1]]
    else:
        out = ["# simpsons (recompilador): hash FNV-1a de 32 bits"]
    for reg in v.registros:
        p = reg.split()
        if p[0] == "H":
            out.append("H %s %s %s" % (p[1], p[2].lower(), p[3].lower()))
        elif p[0] == "W" and p[2] == "main" and int(p[3], 16) in (0x1FC6, 0x1FC7):
            out.append("W %s %04X %02X" % (p[1], int(p[3], 16), int(p[4], 16)))
        elif p[0] == "R" and p[2] == "main" and int(p[3], 16) == 0x1FC4:
            out.append("I %s" % p[1])
    out.append("# cuadros %d, fotogramas %d" % v.fin)
    return out


def huella(v):
    h = hashlib.sha256()
    for reg in v.registros:
        h.update(reg.encode("ascii", "replace") + b"\n")
    return h.hexdigest()


def _escribir(lineas, ruta, crlf=False):
    fin = "\r\n" if crlf else "\n"
    datos = (fin.join(lineas) + fin).encode("ascii")
    if ruta in (None, "-"):
        sys.stdout.flush()
        sys.stdout.buffer.write(datos)
        sys.stdout.buffer.flush()
    else:
        with open(ruta, "wb") as f:
            f.write(datos)


# -- audio --------------------------------------------------------------------------------------------------------
def audio(ref, otro):
    """Compara dos WAV de 16 bits: nivel, correlación por tramos de 0,1 s y espectro medio (necesita numpy)."""
    try:
        import numpy as np
    except ImportError:
        print("El audio necesita numpy (y scipy, si quieres mejor remuestreo). Sin instalar nada:\n"
              "  uv run --with numpy --with scipy python tools/oraculo/oraculo.py audio %s %s" % (ref, otro),
              file=sys.stderr)
        return 2
    import wave
    try:
        from scipy.signal import resample_poly
    except ImportError:
        resample_poly = None

    def leer(ruta):
        with wave.open(ruta, "rb") as w:
            if w.getsampwidth() != 2:
                raise ErrorFormato("%s: solo se admite PCM de 16 bits" % ruta)
            n, canales, tasa = w.getnframes(), w.getnchannels(), w.getframerate()
            datos = np.frombuffer(w.readframes(n), dtype="<i2").reshape(-1, canales).astype(np.float64)
        return datos, tasa

    def remuestrear(x, de, a):
        if de == a:
            return x
        if resample_poly is not None:
            from math import gcd
            g = gcd(a, de)
            return resample_poly(x, a // g, de // g, axis=0)
        n = int(len(x) * a / de)
        t = np.arange(n) * de / a
        i = np.minimum(t.astype(np.int64), len(x) - 2)
        f = (t - i)[:, None]
        return x[i] * (1 - f) + x[i + 1] * f

    A, ta = leer(ref)
    B, tb = leer(otro)
    B = remuestrear(B, tb, ta)
    n = min(len(A), len(B))
    print("REF %.2f s a %d Hz; OTRO %.2f s (%s)" % (len(A) / ta, ta, len(B) / ta,
          "remuestreado desde %d Hz" % tb if tb != ta else "misma tasa") +
          ("" if resample_poly is not None or tb == ta else "; sin scipy: interpolación lineal"))
    A, B = A[:n], B[:n]
    tramo = ta // 10
    filas = n // tramo

    def rms(x):
        return float(np.sqrt(np.mean(x ** 2))) if len(x) else 0.0

    print("nivel global (RMS): REF %.1f, OTRO %.1f" % (rms(A), rms(B)))
    corr_t, rel_t = [], []
    for k in range(filas):
        a = A[k * tramo:(k + 1) * tramo].mean(axis=1)
        b = B[k * tramo:(k + 1) * tramo].mean(axis=1)
        ra, rb = rms(a), rms(b)
        if ra < 20 and rb < 20:
            continue
        rel_t.append(rb / ra if ra > 0 else float("inf"))
        mejor = -1.0
        for d in range(-ta // 50, ta // 50 + 1, 4):
            x, y = (a[d:], b[:len(b) - d]) if d >= 0 else (a[:d], b[-d:])
            if rms(x) == 0 or rms(y) == 0:
                continue
            mejor = max(mejor, float(np.dot(x, y) / (np.linalg.norm(x) * np.linalg.norm(y))))
        corr_t.append(mejor)
    corr_t = np.array(corr_t)
    print("tramos con sonido: %d de %d" % (len(corr_t), filas))
    if len(corr_t):
        rel = np.array(rel_t)
        print("correlación por tramo: mediana %.3f, mínima %.3f, con más de 0,9: %d, con menos de 0,5: %d" %
              (np.median(corr_t), corr_t.min(), (corr_t > 0.9).sum(), (corr_t < 0.5).sum()))
        print("relación de niveles OTRO/REF por tramo: mediana %.3f, mín %.3f, máx %.3f" %
              (np.median(rel), rel.min(), rel.max()))

    def bandas(x, lista):
        x = x.mean(axis=1)
        m = len(x) // 4096
        if m == 0:
            return [float("nan")] * len(lista)
        esp = np.abs(np.fft.rfft(x[:m * 4096].reshape(m, 4096) * np.hanning(4096), axis=1)).mean(axis=0)
        f = np.fft.rfftfreq(4096, 1 / ta)
        return [esp[(f >= lo) & (f < hi)].mean() for lo, hi in lista]

    lista = [(0, 200), (200, 800), (800, 3000), (3000, 8000), (8000, 20000)]
    for (lo, hi), ea, eb in zip(lista, bandas(A, lista), bandas(B, lista)):
        print("banda %5d-%5d Hz: REF %9.1f, OTRO %9.1f, relación %.3f" % (lo, hi, ea, eb, eb / ea if ea else float("nan")))
    return 0


# -- imágenes -----------------------------------------------------------------------------------------------------
_FIRMA_PNG = b"\x89PNG\r\n\x1a\n"


def leer_png(ruta):
    """Lee un PNG sin entrelazar de 8 bits, RGB o RGBA, con la biblioteca estándar. Devuelve (ancho, alto, bytes RGB)."""
    with open(ruta, "rb") as f:
        d = f.read()
    if d[:8] != _FIRMA_PNG:
        raise ErrorFormato("%s: no es un PNG" % ruta)
    i, idat, cab = 8, [], None
    while i + 8 <= len(d):
        n, tipo = struct.unpack(">I4s", d[i:i + 8])
        trozo = d[i + 8:i + 8 + n]
        if len(trozo) != n:
            raise ErrorFormato("%s: PNG cortado" % ruta)
        if tipo == b"IHDR":
            cab = struct.unpack(">IIBBBBB", trozo)
        elif tipo == b"IDAT":
            idat.append(trozo)
        elif tipo == b"IEND":
            break
        i += 12 + n
    if cab is None or not idat:
        raise ErrorFormato("%s: PNG sin cabecera o sin datos" % ruta)
    ancho, alto, profundidad, tipo_color, _, _, entrelazado = cab
    if profundidad != 8 or tipo_color not in (2, 6) or entrelazado != 0:
        raise ErrorFormato("%s: solo se admiten PNG de 8 bits, RGB o RGBA y sin entrelazar" % ruta)
    try:
        crudo = zlib.decompress(b"".join(idat))
    except zlib.error as e:
        raise ErrorFormato("%s: datos del PNG dañados (%s)" % (ruta, e))
    bpp = 3 if tipo_color == 2 else 4
    fila = ancho * bpp
    if len(crudo) < (fila + 1) * alto:
        raise ErrorFormato("%s: PNG con menos datos de los que dice su cabecera" % ruta)
    salida, previa = bytearray(), bytearray(fila)
    p = 0
    for _ in range(alto):
        filtro = crudo[p]
        cur = bytearray(crudo[p + 1:p + 1 + fila])
        p += 1 + fila
        if filtro == 2:
            cur = bytearray((a + b) & 255 for a, b in zip(cur, previa))
        elif filtro in (1, 3, 4):
            for x in range(fila):
                a = cur[x - bpp] if x >= bpp else 0
                b = previa[x]
                if filtro == 1:
                    pred = a
                elif filtro == 3:
                    pred = (a + b) >> 1
                else:
                    c = previa[x - bpp] if x >= bpp else 0
                    pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                    pred = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                cur[x] = (cur[x] + pred) & 255
        elif filtro != 0:
            raise ErrorFormato("%s: filtro de PNG desconocido (%d)" % (ruta, filtro))
        salida += cur
        previa = cur
    if bpp == 4:
        salida = bytearray(b for k, b in enumerate(salida) if k % 4 != 3)
    return ancho, alto, bytes(salida)


def escribir_png(ruta, ancho, alto, rgb):
    """Escribe un PNG RGB de 8 bits (sin filtro) con la biblioteca estándar."""
    def trozo(tipo, datos):
        c = struct.pack(">I", zlib.crc32(tipo + datos) & 0xFFFFFFFF)
        return struct.pack(">I", len(datos)) + tipo + datos + c

    fila = ancho * 3
    crudo = b"".join(b"\x00" + rgb[y * fila:(y + 1) * fila] for y in range(alto))
    with open(ruta, "wb") as f:
        f.write(_FIRMA_PNG + trozo(b"IHDR", struct.pack(">IIBBBBB", ancho, alto, 8, 2, 0, 0, 0)) +
                trozo(b"IDAT", zlib.compress(crudo, 6)) + trozo(b"IEND", b""))


def imagenes(ref, otra, cada=250, primero=None, n=None, carpeta_diff=None):
    """Compara píxel a píxel las capturas de `ref` (0000.png, 0001.png... como las guarda MAME) con las de `otra`
    (cuadro_<primero + j * cada>.png, como las guarda el programa del juego). Devuelve un dict con un resultado por captura."""
    primero = cada if primero is None else primero
    if n is None:
        n = len([x for x in os.listdir(ref) if re.fullmatch(r"\d{4}\.png", x)])
    if n == 0:
        raise ErrorFormato("%s: no hay capturas (0000.png, 0001.png...)" % ref)
    if carpeta_diff:
        os.makedirs(carpeta_diff, exist_ok=True)
    capturas, errores = [], []
    for j in range(n):
        nombre = "cuadro_%05d.png" % (primero + j * cada)
        a_ruta, b_ruta = os.path.join(ref, "%04d.png" % j), os.path.join(otra, nombre)
        a, b = leer_png(a_ruta), leer_png(b_ruta)
        if a[:2] != b[:2]:
            errores.append("%s: %dx%d contra %dx%d" % (nombre, a[0], a[1], b[0], b[1]))
            continue
        ancho, alto, da, db = a[0], a[1], a[2], b[2]
        distintos, maximo, xs, ys = 0, 0, [], []
        if da != db:
            for k in range(0, len(da), 3):
                if da[k:k + 3] != db[k:k + 3]:
                    distintos += 1
                    maximo = max(maximo, max(abs(da[k + c] - db[k + c]) for c in range(3)))
                    xs.append((k // 3) % ancho)
                    ys.append((k // 3) // ancho)
        c = {"captura": j, "archivo": nombre, "distintos": distintos, "total": ancho * alto, "maximo": maximo,
             "caja": [min(xs), min(ys), max(xs), max(ys)] if distintos else None}
        capturas.append(c)
        if distintos and carpeta_diff:
            dif = bytearray()
            for k in range(0, len(da), 3):
                dif += bytes(min(255, 4 * abs(da[k + q] - db[k + q])) for q in range(3))
            filas = []
            for y in range(alto):
                filas.append(da[y * ancho * 3:(y + 1) * ancho * 3] + db[y * ancho * 3:(y + 1) * ancho * 3] +
                             bytes(dif[y * ancho * 3:(y + 1) * ancho * 3]))
            escribir_png(os.path.join(carpeta_diff, nombre), ancho * 3, alto, b"".join(filas))
    iguales = not errores and all(c["distintos"] == 0 for c in capturas)
    return {"referencia": ref, "otra": otra, "capturas": capturas, "errores": errores, "iguales": iguales}


def informe_imagenes(r, salida):
    for c in r["capturas"]:
        if c["distintos"]:
            salida.write("%s: %d píxeles distintos de %d (%.2f %%), diferencia máxima %d, caja %s\n" % (
                c["archivo"], c["distintos"], c["total"], 100.0 * c["distintos"] / c["total"], c["maximo"],
                tuple(c["caja"])))
        else:
            salida.write("%s: idéntica\n" % c["archivo"])
    for e in r["errores"]:
        salida.write("ERROR: %s\n" % e)
    n = len(r["capturas"])
    salida.write("%d capturas comparadas: %d idénticas, %d distintas%s\n" % (
        n, sum(1 for c in r["capturas"] if not c["distintos"]), sum(1 for c in r["capturas"] if c["distintos"]),
        ", %d con error" % len(r["errores"]) if r["errores"] else ""))
    salida.write("IGUALES: todas las capturas son idénticas píxel a píxel\n" if r["iguales"] else
                 "DIFERENCIAS: ver arriba\n")


# -- línea de órdenes ---------------------------------------------------------------------------------------------
def main(argv=None):
    for flujo in (sys.stdout, sys.stderr):
        # En una tubería o un archivo, UTF-8 (en una consola de Windows se deja la codificación de la consola)
        if hasattr(flujo, "reconfigure") and not flujo.isatty():
            flujo.reconfigure(encoding="utf-8", errors="replace")
    ap = argparse.ArgumentParser(prog="oraculo.py", description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="orden", required=True)
    c = sub.add_parser("comparar", help="primer cuadro y región que difieren entre dos volcados")
    c.add_argument("a", metavar="A", help="volcado de referencia (normalmente el de MAME)")
    c.add_argument("b", metavar="B", help="volcado a comparar (normalmente el del recompilador)")
    c.add_argument("--json", action="store_true", help="resultado en JSON")
    s = sub.add_parser("validar", help="comprueba que el archivo cumple el formato v1")
    s.add_argument("archivo")
    h = sub.add_parser("huella", help="SHA-256 de los registros, sin cabecera ni pie")
    h.add_argument("archivo")
    lg = sub.add_parser("legado", help="exporta un volcado v1 de Simpsons al formato anterior")
    lg.add_argument("archivo")
    lg.add_argument("-o", "--salida", default="-")
    lg.add_argument("--crlf", action="store_true",
                    help="finales de línea CRLF, como los escribía el modo texto de Windows (así se reproduce el SHA-256 de referencia)")
    im = sub.add_parser("importar", help="pasa un volcado anterior de Simpsons al formato v1")
    im.add_argument("archivo")
    im.add_argument("-o", "--salida", required=True)
    au = sub.add_parser("audio", help="compara dos WAV (necesita numpy)")
    au.add_argument("ref")
    au.add_argument("otro")
    ig = sub.add_parser("imagenes", help="compara píxel a píxel las capturas de dos carpetas")
    ig.add_argument("ref", metavar="REF", help="carpeta de referencia (las capturas de MAME: 0000.png, 0001.png...)")
    ig.add_argument("otra", metavar="OTRA", help="carpeta propia (cuadro_<PRIMERO + j * CADA>.png)")
    ig.add_argument("--cada", type=int, default=250, help="fotogramas entre capturas (250)")
    ig.add_argument("--primero", type=int, help="número del cuadro_N.png de la captura 0 (por omisión, CADA)")
    ig.add_argument("--n", type=int, help="cuántas capturas comparar (todas las de REF)")
    ig.add_argument("--json", action="store_true", help="resultado en JSON")
    ig.add_argument("--diff", metavar="CARPETA", help="guarda REF | OTRA | diferencia x4 de cada captura que difiere")
    args = ap.parse_args(argv)
    try:
        if args.orden == "comparar":
            r = comparar_archivos(args.a, args.b)
            if args.json:
                json.dump(r, sys.stdout, indent=2, ensure_ascii=False)
                print()
            else:
                informe(r, sys.stdout)
            return 2 if r["errores"] else (0 if r["iguales"] else 1)
        if args.orden == "validar":
            v = Volcado.leer(args.archivo)
            print("%s: válido (juego %s, emisor %s, %d regiones, %d H, %d eventos%s)" % (
                args.archivo, v.juego, " ".join(v.emisor), len(v.regiones), len(v.hashes), len(v.eventos),
                "" if v.completo else "; SIN PIE: incompleto"))
            return 0 if v.completo else 1
        if args.orden == "huella":
            print("%s *%s" % (huella(Volcado.leer(args.archivo)), args.archivo))
            return 0
        if args.orden == "legado":
            _escribir(exportar_legado(Volcado.leer(args.archivo)), args.salida, args.crlf)
            return 0
        if args.orden == "importar":
            _escribir(importar_legado(args.archivo), args.salida)
            Volcado.leer(args.salida)    # comprueba lo que acaba de escribir
            return 0
        if args.orden == "audio":
            return audio(args.ref, args.otro)
        if args.orden == "imagenes":
            r = imagenes(args.ref, args.otra, args.cada, args.primero, args.n, args.diff)
            if args.json:
                json.dump(r, sys.stdout, indent=2, ensure_ascii=False)
                print()
            else:
                informe_imagenes(r, sys.stdout)
            return 2 if r["errores"] else (0 if r["iguales"] else 1)
    except ErrorFormato as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    except OSError as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 2


if __name__ == "__main__":
    sys.exit(main())
