#!/usr/bin/env python3
"""Escribe juegos/<id>/src/<id>_juego.c midiendo cada set en MAME: dónde está su E/S, qué CPS-B lleva y qué mapeador.

    python placas/cps1/tools/medir_juego.py ID --rompath RUTA [--mame RUTA] [-o ARCHIVO]

Los sets salen de su ficha.md. Lo demás se mide, con el juego quieto y sin leer el código de MAME:

  mame/perfil_es.lua     qué contesta cada palabra de la E/S y dónde aparece cada botón
  mame/volcar_regiones.lua  qué ROM del programa entran sin intercambiar sus bytes, que `mame -listxml` no lo dice (va a tools/rarezas.py), y, con la
                         placa QSound, qué lee el Z80 como código y como dato: con eso kabuki_clave.c dice cuál de las claves conocidas lleva
  mame/medir_video.lua   qué registros del CPS-B mandan en la paleta, en las capas y en la prioridad, y qué loseta sale con cada código

Los sets que miden igual van en la misma fila. Lo que la placa no sabe hacer (más de cuatro jugadores, un botón que no conoce, un CPS-B que no
contesta) es un error que lo nombra, y no se escribe nada. Con MAME_GUARDADO, lo que deja MAME no se repite.
Solo biblioteca estándar.
"""
import argparse
import concurrent.futures
import functools
import hashlib
import json
import os
import re
import sys
import tempfile
import threading

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(PLACA))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tests"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tools"))
import comun  # noqa: E402
import mame_guardado  # noqa: E402
import sets_desde_ficha  # noqa: E402
from comun import ErrorHerramienta  # noqa: E402

ANCHO, ALTO = 384, 224
PASO = 0x100                    # el de medir_video.lua
PRIMOS = [3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131, 137]
SIN = 0xFF                      # CPS1_SIN
# Cómo está cada tipo de loseta en su escena: columnas, filas, lado en píxeles, unidades de 8x8 que mide su código, y su nombre en C
TIPOS = {"obj": (24, 14, 16, 2, "CPS1_TILE_OBJ"), "s1": (48, 28, 8, 1, "CPS1_TILE_S1"), "s2": (24, 14, 16, 2, "CPS1_TILE_S2"),
         "s3": (12, 7, 32, 8, "CPS1_TILE_S3")}


# -- Correr MAME ---------------------------------------------------------------------------------------------------------------
def medir_en_mame(mame, rompath, set_, padre, guion, segundos, archivos):
    """{archivo: sus bytes} de lo que deja un guion de placas/cps1/mame con ese set."""
    with tempfile.TemporaryDirectory() as d:
        orden = [mame, set_, "-rompath", rompath, "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo", "-autoboot_delay", "0",
                 "-autoboot_script", os.path.join(PLACA, "mame", guion), "-seconds_to_run", str(segundos)]
        r = mame_guardado.correr(orden, d, dict(os.environ, CPS1_SALIDA=d.replace("\\", "/")), {set_, padre}, 600)
        res = {}
        for n in archivos:
            ruta = os.path.join(d, n)
            if not os.path.exists(ruta):
                raise ErrorHerramienta("%s: MAME no escribió %s con %s: %s" % (set_, n, guion, (r.stdout + r.stderr).strip()[-600:]))
            with open(ruta, "rb") as f:
                res[n] = f.read()
        return res


# -- Las ROM del programa -------------------------------------------------------------------------------------------------------
def sueltas(roms):
    """Los archivos del programa que no van en pareja, un byte cada uno: la ficha no dice en qué orden entran sus bytes."""
    prog = [r for r in roms if r.region == "maincpu" and r.estado != "nodump"]
    sitios = {(int(r.offset or "0", 16), r.tam) for r in prog}
    return [r for r in prog if (int(r.offset or "0", 16) ^ 1, r.tam) not in sitios]


def derechas(roms, region):
    """De esos, los que en la región de MAME están tal como en el archivo, por su SHA-1. Lo normal es que vayan intercambiados."""
    res = []
    for r in sueltas(roms):
        desp = int(r.offset or "0", 16)
        if hashlib.sha1(region[desp:desp + r.tam]).hexdigest() == r.sha1:
            res.append(r.nombre)
    return tuple(res)


def rarezas_en_python(raras):
    """El texto de juegos/<id>/tools/rarezas.py."""
    filas = "".join('    "%s": {"sin_intercambio": (%s,)},\n' % (s, ", ".join('"%s"' % n for n in v)) for s, v in raras.items())
    return ('"""Lo que MAME carga distinto de lo normal en cada set (placas/cps1/tools/regiones.py). Lo escribió\n'
            'placas/cps1/tools/medir_juego.py comparando con la región que arma MAME 0.289."""\n\nRAREZAS = {\n%s}\n' % filas)


# -- La E/S --------------------------------------------------------------------------------------------------------------------
def leer_perfil(texto):
    """({nombre: palabras}, {botón: [(dirección, en reposo, pulsado)]}) de perfil.txt; las monedas, sin el bloqueo. Lo que cierra las monedas 3
    y 4 va en palabras["cierra"]: {botón: [(registro, bits)]}."""
    palabras, botones = {}, {}
    for linea in texto.splitlines():
        partes = linea.split()
        if partes[0] == "boton":
            if partes[2] != "0000":
                botones[partes[1]] = [(int(x[:6], 16) - 0x800000, int(x[7:11], 16), int(x[12:16], 16)) for x in partes[3:]]
        elif partes[0] == "cierra":
            palabras.setdefault("cierra", {})[partes[1]] = [(int(x[:6], 16) - 0x800000, int(x[7:], 16)) for x in partes[2:]]
        elif partes[0] not in ("prot", "fin"):
            palabras[partes[0]] = [None if x == "----" else int(x, 16) for x in partes[1:]]        # ----: no se leyó
    if not texto.rstrip().endswith("fin"):
        raise ErrorHerramienta("el perfil de la E/S no llegó al final")
    return palabras, botones


def multiplicador(a, b):
    """(factor, factor, mitad baja, mitad alta) del CPS-B, en desplazamientos: lo que contesta con un primo en cada registro (a) y con el
    primo por 257 (b). None si no multiplica; la mitad alta es SIN en los que no la contestan."""
    for lo in range(32):
        for i in range(32):
            for j in range(i + 1, 32):
                p = PRIMOS[i] * PRIMOS[j]
                if a[lo] == p & 0xFFFF and b[lo] == p * 257 * 257 & 0xFFFF:
                    altas = [2 * hi for hi in range(32) if hi != lo and a[hi] == p >> 16 and b[hi] == p * 257 * 257 >> 16 & 0xFFFF]
                    return 2 * i, 2 * j, 2 * lo, altas[0] if altas else SIN
    return None


def jugador_extra(botones, j, in1):
    """(dónde va el jugador 3 o el 4, desde 0x800000, y si tiene botón 3), o None si el set no lo tiene. Su forma tiene que ser la que conoce la
    placa: el botón 3 va con los de P1 y P2, en `in1` (su dirección y las de sus espejos)."""
    suyos = {n[3:]: v for n, v in botones.items() if n.startswith("p%d." % j)}
    if not suyos:
        return None
    bits = {"der": 0x01, "izq": 0x02, "aba": 0x04, "arr": 0x08, "b1": 0x10, "b2": 0x20, "moneda": 0x40, "start": 0x80}
    sitio = suyos["der"][0][0] if suyos.get("der") else None
    esperados = {n: [(sitio, 0xFF, 0xFF ^ bit)] for n, bit in bits.items()}
    if "b3" in suyos:
        esperados["b3"] = [(donde, 0xFFFF, 0xFFFF ^ (0x80 << 8 * (j - 3))) for donde in in1]
    if suyos != esperados:
        raise ErrorHerramienta("el jugador %d no va como la placa sabe: %s" % (j, "; ".join("%s %s" % x for x in sorted(suyos.items()))))
    return sitio, "b3" in suyos


def es_de(texto):
    """Los campos de Cps1Placa de un set, en C, según su perfil.txt."""
    palabras, botones = leer_perfil(texto)
    raros = sorted(n for n in botones if not re.fullmatch(r"p[1-4]\.(der|izq|aba|arr|b[1-6]|moneda|start)|prueba|servicio", n))
    if raros:
        raise ErrorHerramienta("controles que la placa no tiene: %s" % ", ".join(raros))
    faltan = [n for n in ("p1.der", "p1.start", "p1.moneda") if not botones.get(n)]
    if faltan:
        raise ErrorHerramienta("controles que no aparecen en la E/S: %s" % ", ".join(faltan))
    if not any(palabras["cpsb140_a"][1:]):
        raise ErrorHerramienta("el CPS-B no contesta en 0x800140")
    a, b = ([0xFFFF if x is None else x for x in palabras[n]] for n in ("cpsb140_a", "cpsb140_b"))
    campos = {"cpsb": "0x140"}
    if any(palabras["cpsb1c0_a"]):
        campos["cpsb_espejo"] = "0x1C0"

    mul, usados = multiplicador(a, b), set()
    if mul:
        campos["mul"] = "{ %s }" % ", ".join("CPS1_SIN" if x == SIN else "0x%02X" % x for x in mul)
        usados = {mul[2], mul[3]}
    elif a[0] == PRIMOS[0] ** 2 or a[0] == 0:
        campos["mul"] = "CPS1_CUADRADO"
        usados = {0} if a[0] else set()
    else:
        campos["mul"] = "CPS1_SIN_MUL"

    p4 = botones.get("p1.b4", [])
    changer = bool(p4) and p4[0][0] < 8
    n = sum(1 for k in (1, 2, 3) if botones.get("p1.b%d" % k))
    if n < 3 and not changer:
        if not n or not all(botones.get("p1.b%d" % (k + 1)) for k in range(n)):
            raise ErrorHerramienta("los botones no son los primeros de tres: %s" % ", ".join(sorted(b for b in botones if b.startswith("p1.b"))))
        campos["botones"] = str(n)
    in2 = p4[0] if p4 and not changer else None
    if in2:
        dir_, reposo, pulsado = in2
        forma = {(0, 1): "CPS1_IN2_BAJO", (1, 0): "CPS1_IN2_ALTO", (1, 1): "CPS1_IN2_DOBLE"}
        cambia = reposo ^ pulsado
        campos.update(in2="0x%X" % dir_, in2_forma=forma[int(cambia > 0xFF), int(bool(cambia & 0xFF))])
        usados.add(dir_ - 0x140)
    else:
        campos["in2_forma"] = "CPS1_IN2_NADA"
    extra = [jugador_extra(botones, j, [x[0] for x in botones["p1.der"]]) for j in (3, 4)]
    if any(extra):
        con_b3 = {x[1] for x in extra if x}
        if len(con_b3) > 1:
            raise ErrorHerramienta("solo uno de los jugadores 3 y 4 tiene botón 3")
        if con_b3 == {True}:
            campos["extra_b3"] = "1"
        extra = [x and x[0] for x in extra]
        campos["extra"] = "{ %s }" % ", ".join("0x%X" % (x or 0) for x in extra)
        usados |= {x - 0x140 for x in extra if x}
        cierra = [palabras.get("cierra", {}).get("p%d.moneda" % j, []) for j in (3, 4)]
        registros = {r for c in cierra for r, _ in c}
        if len(registros) > 1 or any(x and registros and not c or any(bits & ~0xFF or not bits for _, bits in c) for x, c in zip(extra, cierra)):
            raise ErrorHerramienta("las monedas 3 y 4 no se cierran como la placa sabe: %s" % palabras["cierra"])
        if registros:
            campos["extra_cierre"] = "0x%X" % registros.pop()
            campos["extra_abre"] = "{ %s }" % ", ".join("0x%02X" % (c[0][1] if c else 0) for c in cierra)
    if not botones.get("prueba") and not changer:
        campos["sin_prueba"] = "1"

    ids = [(2 * r, a[r]) for r in range(32) if a[r] != 0xFFFF and a[r] == b[r] and 2 * r not in usados]
    if len(ids) > 1:
        raise ErrorHerramienta("el CPS-B contesta valores fijos en más de un registro: %s" % ", ".join("%02x=%04x" % x for x in ids))
    campos["id_reg"], campos["id"] = ("0x%02X" % ids[0][0], "0x%04X" % ids[0][1]) if ids else ("CPS1_SIN", "0")

    (in0, reposo, pulsado), in1 = botones["p1.start"][0], botones["p1.der"][0][0]
    campos["in0"], campos["in1"] = "0x%X" % in0, "0x%X" % in1
    if (reposo ^ pulsado) & 0xFF:
        campos["doble"] = "1"
    if changer:
        campos["changer"] = "1"
    campos["dip"] = "{ %s }" % ", ".join("0x%02X" % (palabras["es0"][in0 // 2 + k] >> 8) for k in (1, 2, 3))
    campos["latch"] = "0x180"
    return campos


# -- La placa QSound -----------------------------------------------------------------------------------------------------------
@functools.lru_cache(maxsize=None)
def clave_de(codigo, datos):
    """El nombre en C del Kabuki que da esos dos descifrados (kabuki_clave.c), o None si la placa no lo conoce."""
    sys.path.insert(0, os.path.join(PLACA, "tests"))
    import test_cps1 as t
    cc = t.compilador()
    if not cc:
        raise ErrorHerramienta("sin compilador de C")
    with tempfile.TemporaryDirectory() as d:
        exe, rutas = os.path.join(d, "kabuki_clave" + (".exe" if os.name == "nt" else "")), [os.path.join(d, n) for n in ("codigo", "datos")]
        for ruta, contenido in zip(rutas, (codigo, datos)):
            with open(ruta, "wb") as f:
                f.write(contenido)
        t.compilar(cc, exe, [os.path.join(PLACA, "tools", "kabuki_clave.c")])
        r = t.ejecutar([exe] + rutas)
    if r.returncode:
        raise ErrorHerramienta("kabuki_clave: " + r.stderr.strip())
    nombres = r.stdout.split()
    return nombres[0] if len(nombres) == 1 else None


def qsound_de(texto, regiones):
    """Los campos de Cps1Perfil de un set con la placa QSound, en C: () si no la lleva. `regiones()` da codigo.bin y audiocpu.bin."""
    palabras, _ = leer_perfil(texto)
    if "esqs" not in palabras:
        return ()
    codigo, datos = regiones()
    clave = clave_de(codigo, datos[:len(codigo)])
    if not clave:
        raise ErrorHerramienta("la clave de su Kabuki no es de las que la placa conoce")
    return (("kabuki", "&" + clave),) + ((("z80_abierto", "1"),) if any(palabras["zrom"]) else ())


# -- El dibujo -----------------------------------------------------------------------------------------------------------------
def leer_video(texto):
    """(registros del CPS-B, [(tipo, códigos)] de cada escena) de video.txt. La de las estrellas, en vez de códigos, lleva el fotograma y los
    cuatro desplazamientos."""
    reg, escenas = {"prioridad": {}, "enciende": {}}, []
    for linea in texto.splitlines():
        que, *resto = linea.split()
        if que == "error":
            raise ErrorHerramienta("al medir el dibujo: " + " ".join(resto))
        if que == "escena":
            escenas.append((resto[1], [int(x, 16) for x in resto[2:]]))
        elif que in ("prioridad", "enciende"):
            reg[que].setdefault(int(resto[0]), []).append(int(resto[1], 16))
        elif que != "fin":
            reg.setdefault(que, []).append(int(resto[0], 16))
    if not texto.rstrip().endswith("fin"):
        raise ErrorHerramienta("la medida del dibujo no llegó al final")
    return reg, escenas


def cpsb_de(reg):
    """(capas, prioridad, paleta, enciende) de un CPS-B, como en Cps1CpsB."""
    for que in ("paleta", "capas"):
        if len(reg.get(que, [])) != 1:
            raise ErrorHerramienta("el registro de %s del CPS-B no es uno solo: %s" % (que, reg.get(que)))
    if sorted(reg["prioridad"]) != [0, 1, 2, 3] or any(len(v) != 1 for v in reg["prioridad"].values()):
        raise ErrorHerramienta("los registros de prioridad del CPS-B no son cuatro: %s" % reg["prioridad"])
    return reg["capas"][0], tuple(reg["prioridad"][g][0] for g in range(4)), reg["paleta"][0], tuple(reg["enciende"][c][0] for c in (1, 2, 3))


@functools.lru_cache(maxsize=1 << 16)
def en_rom(fila):
    """Los cuatro bytes de ROM de 8 píxeles seguidos: un plano cada uno, con el bit 7 a la izquierda."""
    return bytes(sum((rojo // 17 >> plano & 1) << 7 - x for x, rojo in enumerate(fila)) for plano in range(4))


def losetas_vistas(escenas, bin_):
    """{tipo: {código en unidades: (los bytes de ROM de esa loseta, si es la mitad derecha de su unidad)}}"""
    vistas, rojos = {t: {} for t in TIPOS}, bin_[2::4]
    for n, (tipo, codigos) in enumerate(escenas):
        if tipo not in TIPOS:
            continue
        cols, _, lado, unidades, _ = TIPOS[tipo]
        for i, codigo in enumerate(codigos):
            ini = n * ANCHO * ALTO + i // cols * lado * ANCHO + i % cols * lado
            loseta = b"".join(en_rom(rojos[f + k:f + k + 8]) for f in range(ini, ini + lado * ANCHO, ANCHO) for k in range(0, lado, 8))
            vistas[tipo][codigo * unidades] = loseta, tipo == "s1" and i % cols % 2 == 1
    return vistas


def comprobar_estrellas(escenas, bin_, gfx):
    """Las estrellas que se ven tienen que ser las que dibuja la placa (estrellas, en cps1_video.c): las del principio de los gráficos."""
    for n, (tipo, valores) in enumerate(escenas):
        if tipo != "estrellas":
            continue
        cuadro, x1, y1, x2, y2 = valores
        esperadas = {}
        for byte, color, dx, dy in ((4, 0xA00, x2, y2), (0, 0x800, x1, y1)):
            for i in range(0x1000):
                b = gfx[8 * i + byte]
                x, y = (i // 256 * 32 + b % 32 - dx) % 512 - 64, (i % 256 - dy) % 256 - 16
                if b % 32 != 15 and 0 <= x < ANCHO and 0 <= y < ALTO:
                    esperadas[y * ANCHO + x] = color + b // 32 * 16 + ((cuadro - 1) // 16) % (15 if b & 0x80 else 16)
        azul, verde, rojo = (bin_[4 * n * ANCHO * ALTO + k:4 * (n + 1) * ANCHO * ALTO:4] for k in range(3))
        vistas = {i: (r // 17) << 8 | (g // 17) << 4 | b // 17 for i, (r, g, b) in enumerate(zip(rojo, verde, azul))
                  if (r, g, b) != (0xBB, 0xFF, 0xFF)}
        if not vistas or vistas != {i: c for i, c in esperadas.items() if c != 0xBFF}:
            raise ErrorHerramienta("las estrellas no son las que dibuja la placa: se ven %d y tendrían que ser %d" % (len(vistas), len(esperadas)))


class Graficos:
    """Dónde está cada loseta en la ROM de gráficos, en unidades de 8x8 (64 bytes)."""

    def __init__(self, gfx):
        self.gfx, self.unidades, self.indices = gfx, len(gfx) // 64, {}

    def bytes_de(self, unidad, tam, derecha):
        """Los `tam` bytes que hay en una unidad, como los da en_rom: de las de 8x8 (32 bytes), la mitad que se ve."""
        u = self.gfx[unidad * 64:unidad * 64 + max(tam, 64)]
        return u if tam > 32 else b"".join(u[k:k + 4] for k in range(4 if derecha else 0, 64, 8))

    def donde(self, loseta, derecha):
        """El conjunto de unidades donde está esa loseta."""
        tam = len(loseta)
        clave = tam, derecha
        if clave not in self.indices:
            indice, paso = {}, max(1, tam // 64)
            for u in range(0, self.unidades, paso):
                indice.setdefault(self.bytes_de(u, tam, derecha), []).append(u)
            self.indices[clave] = indice
        return self.indices[clave].get(loseta, ())


def bancos_por_tramo(vistas, graficos, tam_banco):
    """{tipo: [banco o None de cada tramo de PASO unidades]} si todos los códigos vistos caben en bancos de ese tamaño; si no, None.

    Una loseta vacía no dice si su código no lleva a ningún banco o lleva a un hueco de la ROM: el tramo sigue en el banco de al lado, si
    en él también se vería vacío."""
    res = {}
    for tipo, codigos in vistas.items():
        tramos = {}
        for codigo, (loseta, derecha) in codigos.items():
            tramos.setdefault(codigo // PASO, []).append((codigo, loseta, derecha))
        posibles = []
        for t in range(max(tramos) + 1):
            comunes = None
            for codigo, loseta, derecha in tramos[t]:
                if loseta.strip(b"\xff"):
                    b = {u // tam_banco for u in graficos.donde(loseta, derecha) if u % tam_banco == codigo % tam_banco}
                    comunes = b if comunes is None else comunes & b
            if comunes is not None:
                # una loseta vacía entre otras que no lo son también tiene que estarlo en el banco
                comunes = {b for b in comunes if se_ve_igual(tramos[t], graficos, tam_banco, b)}
                if not comunes:
                    return None
            posibles.append(comunes)
        def dura(b, t):         # en cuántos tramos seguidos vale ese banco
            return next((n for n, p in enumerate(posibles[t:]) if p is not None and b not in p), len(posibles))

        elegidos = []
        for t, p in enumerate(posibles):
            antes = elegidos[-1] if elegidos else None
            elegidos.append(None if p is None else antes if antes in p else max(p, key=lambda b: (dura(b, t), -b)))
        for orden in (range(1, len(elegidos)), range(len(elegidos) - 2, -1, -1)):
            for t in orden:
                vecino = elegidos[t - 1 if orden.step > 0 else t + 1]
                if posibles[t] is None and elegidos[t] is None and vecino is not None and se_ve_igual(tramos[t], graficos, tam_banco, vecino):
                    elegidos[t] = vecino
        res[tipo] = elegidos
    return res


def se_ve_igual(tramo, graficos, tam_banco, banco):
    for codigo, loseta, derecha in tramo:
        u = (banco * tam_banco + codigo % tam_banco) % graficos.unidades
        if graficos.bytes_de(u, len(loseta), derecha) != loseta:
            return False
    return True


@functools.lru_cache(maxsize=None)
def mapa_de(escenas, bin_, gfx):
    """(tamaño del banco, [(tipos, ini, fin, banco)]) del mapeador, con los bancos más grandes que explican lo visto. Muchos clones ven lo
    mismo que su padre: se calcula una vez."""
    vistas, graficos = losetas_vistas(escenas, bin_), Graficos(gfx)
    for bits in range(17, 11, -1):
        por_tramo = bancos_por_tramo(vistas, graficos, 1 << bits)
        if por_tramo:
            rangos = {}
            for tipo, bancos in por_tramo.items():
                ini = 0
                for t in range(1, len(bancos) + 1):
                    if t == len(bancos) or bancos[t] != bancos[ini]:
                        if bancos[ini] is not None:
                            rangos.setdefault((ini * PASO, t * PASO - 1, bancos[ini]), []).append(tipo)
                        ini = t
            return 1 << bits, [(tuple(tipos), *r) for r, tipos in sorted(rangos.items(), key=lambda x: (list(TIPOS).index(x[1][0]), x[0]))]
    raise ErrorHerramienta("no hay un reparto de bancos que explique las losetas que se ven")


def capacidad():
    """(bancos, rangos) que caben en Cps1Mapa."""
    with open(os.path.join(PLACA, "src", "cps1_video.h"), encoding="utf-8") as f:
        texto = f.read()
    return int(re.search(r"u32 bancos\[(\d+)\]", texto).group(1)), int(re.search(r"u8 banco; \} r\[(\d+)\]", texto).group(1))


def catalogo():
    """{(capas, prioridad, paleta, enciende): nombre en C} de los CPS-B que la placa ya conoce."""
    with open(os.path.join(PLACA, "src", "cps1_video.c"), encoding="utf-8") as f:
        filas = re.findall(r"(cps1_b\w+) = \{ (0x\w+), \{ ([^}]*) \}, (0x\w+), \{ ([^}]*) \} \}", f.read())
    lista = lambda t: tuple(int(x, 16) for x in t.split(","))
    res = {}
    for nombre, capas, prioridad, paleta, enciende in filas:
        res.setdefault((int(capas, 16), lista(prioridad), int(paleta, 16), lista(enciende)), nombre)
    return res


# -- El archivo ----------------------------------------------------------------------------------------------------------------
UNO_A_LA_VEZ = threading.Lock()         # para que los sets iguales esperen al primero en vez de repetir la cuenta
ORDEN = ("cpsb", "cpsb_espejo", "mul", "id_reg", "id", "in2", "in2_forma", "in0", "in1", "doble", "botones", "changer", "extra", "extra_b3",
         "extra_cierre", "extra_abre", "sin_prueba", "dip", "latch")


def medir_set(mame, rompath, set_, padre):
    """((E/S en C, CPS-B, mapeador, bits que encienden las estrellas, placa QSound en C), tamaño de la región de gráficos) de un set."""
    def regiones():
        r = medir_en_mame(mame, rompath, set_, padre, "volcar_regiones.lua", 1, ["codigo.bin", "audiocpu.bin"])
        return r["codigo.bin"], r["audiocpu.bin"]

    try:
        perfil = medir_en_mame(mame, rompath, set_, padre, "perfil_es.lua", 20, ["perfil.txt"])["perfil.txt"].decode()
        es = es_de(perfil)
        v = medir_en_mame(mame, rompath, set_, padre, "medir_video.lua", 200, ["video.txt", "escenas.bin", "gfx.bin"])
        reg, escenas = leer_video(v["video.txt"].decode())
        comprobar_estrellas(escenas, v["escenas.bin"], v["gfx.bin"])
        with UNO_A_LA_VEZ:
            sonido = qsound_de(perfil, regiones)
            tam, rangos = mapa_de(tuple((t, tuple(c)) for t, c in escenas), v["escenas.bin"], v["gfx.bin"])
        bancos, caben = capacidad()
        if len(rangos) > caben or max(r[3] for r in rangos) >= bancos:
            raise ErrorHerramienta("el mapeador no cabe en Cps1Mapa: %d rangos y %d bancos" % (len(rangos), max(r[3] for r in rangos) + 1))
        return (tuple((k, es[k]) for k in ORDEN if k in es), cpsb_de(reg), (tam, tuple(rangos)), reg.get("estrellas", [0])[0],
                sonido), len(v["gfx.bin"])
    except ErrorHerramienta as e:
        raise ErrorHerramienta("%s: %s" % (set_, str(e).replace(set_ + ": ", "")))


def derechas_de(mame, rompath, set_, padre, roms):
    """Los archivos del programa de un set que entran sin intercambiar sus bytes."""
    if not sueltas(roms):
        return ()
    return derechas(roms, medir_en_mame(mame, rompath, set_, padre, "volcar_regiones.lua", 1, ["maincpu.bin"])["maincpu.bin"])


def mapa_en_c(nombre, mapa):
    tam, rangos = mapa
    bancos = max(r[3] for r in rangos) + 1
    filas = ["{ %s, 0x%05X, 0x%05X, %d }" % ("CPS1_TILE_TODOS" if len(t) == 4 else " | ".join(TIPOS[x][4] for x in t), ini, fin, b)
             for t, ini, fin, b in rangos]
    return "static const Cps1Mapa %s = {\n    { %s }, %d,\n    { %s }\n};" % (nombre, ", ".join(["0x%X" % tam] * bancos), len(rangos),
                                                                              ",\n      ".join(filas))


def cpsb_en_c(nombre, c):
    lista = lambda v: ", ".join("0x%02X" % x for x in v)
    return "static const Cps1CpsB %s = { 0x%02X, { %s }, 0x%02X, { %s } };" % (nombre, c[0], lista(c[1]), c[2], lista(c[3]))


def en_lineas(sets, ancho=100):
    lineas = [""]
    for s in sets:
        if len(lineas[-1]) + len(s) > ancho:
            lineas.append("")
        lineas[-1] += s + " "
    lineas[-1] = lineas[-1].rstrip()
    return "\n              ".join('"%s"' % x for x in lineas)


def archivo(titulo, medidas, gfx_tam):
    """El texto de <id>_juego.c. `medidas` es {set: lo que da medir_set}, con el padre primero."""
    conocidos, cpsb, mapas, filas = catalogo(), {}, {}, {}
    for s, (es, chip, mapa, estrellas, sonido) in medidas.items():
        filas.setdefault((es, chip, mapa, estrellas, sonido), []).append(s)
        if chip not in conocidos and chip not in cpsb:
            cpsb[chip] = "CPSB" + ("_%d" % (len(cpsb) + 1) if cpsb else "")
        if mapa not in mapas:
            mapas[mapa] = "MAPA" + ("_%d" % (len(mapas) + 1) if mapas else "")
    partes = ["/*\n * %s: lo que la placa CPS1 necesita saber del juego (placas/cps1/src/cps1_juego.h).\n *\n"
              " * Lo escribió placas/cps1/tools/medir_juego.py midiendo cada set en MAME 0.289, sin leer su código. No se edita a mano: se vuelve a\n"
              " * medir.\n */\n#include \"cps1_juego.h\"" % titulo]
    if cpsb:
        partes.append("/* El CPS-B, si no es de los que la placa ya conoce */\n" + "\n".join(cpsb_en_c(n, c) for c, n in cpsb.items()))
    partes.append("/* En qué banco de los gráficos cae cada código de cada plano */\n" + "\n".join(mapa_en_c(n, m) for m, n in mapas.items()))
    perfiles = []
    for (es, chip, mapa, estrellas, sonido), sets in filas.items():
        lineas, linea = [], ""
        for k, v in es:
            campo = ".%s = %s" % (k, v)
            if len(linea) + len(campo) > 105:
                lineas.append(linea)
                linea = ""
            linea += campo + ", "
        lineas.append(linea.rstrip(", "))
        perfiles.append("    { .sets = %s,\n%s      .es = { %s },\n      .video = { .cpsb = &%s, .mapa = &%s%s } }," % (
            en_lineas(sets), "      %s,\n" % ", ".join(".%s = %s" % x for x in sonido) if sonido else "",
            "\n              ".join(x.rstrip() for x in lineas), conocidos.get(chip) or cpsb[chip], mapas[mapa],
            ", .estrellas = 0x%02X" % estrellas if estrellas else ""))
    partes.append("static const Cps1Perfil PERFILES[] = {\n%s\n};" % "\n".join(perfiles))
    partes.append("const Cps1Juego cps1_juego = { &cps1_roms, 0x%X, PERFILES, ROM_N(PERFILES) };" % gfx_tam)
    return "\n\n".join(partes) + "\n"


def leer_ficha(id_):
    """(título, {set: sus ROM} con el padre primero)"""
    with open(os.path.join(RAIZ, "juegos", id_, "ficha.md"), encoding="utf-8") as f:
        _, campos, sets, errores = comun.parsear_ficha(f.read())
    if errores:
        raise ErrorHerramienta("; ".join(errores[:3]))
    tabla, _ = comun.tabla_de_sets(campos.get("Sets", ""))
    return re.sub(r" \([^()]*\)$", "", tabla[id_].titulo), {s: sets[s][1] for s in sorted(sets, key=lambda s: (s != id_, s))}


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Mide en MAME lo que la placa CPS1 necesita saber de un juego y escribe su <id>_juego.c.")
    ap.add_argument("id")
    ap.add_argument("--rompath", default=os.environ.get("MAME_ROMPATH"), help="el -rompath de MAME (o la variable MAME_ROMPATH)")
    ap.add_argument("--mame", help="mame.exe (o la variable MAME_EXE, o el PATH)")
    ap.add_argument("--set", action="append", help="solo estos sets (para probar; no se escribe el archivo sin -o)")
    ap.add_argument("-o", "--salida", help="otro archivo en vez de juegos/<id>/src/<id>_juego.c")
    ap.add_argument("--fallidos", metavar="ARCHIVO", help="deja ahí, en JSON, qué sets no se pudieron medir y por qué (lo usa auto.py)")
    ap.add_argument("--hilos", type=int, default=max(1, (os.cpu_count() or 2) // 3))
    args = ap.parse_args(argv)
    try:
        if not args.rompath:
            raise ErrorHerramienta("falta --rompath")
        mame = comun.encontrar_mame(args.mame)
        titulo, sets = leer_ficha(args.id)
        elegidos = [s for s in sets if not args.set or s in args.set]
        medidas, errores, gfx_tam = {}, {}, 0
        with concurrent.futures.ThreadPoolExecutor(args.hilos) as hilos:
            orden = {s: hilos.submit(derechas_de, mame, args.rompath, s, args.id, sets[s]) for s in elegidos}
            futuros = {s: hilos.submit(medir_set, mame, args.rompath, s, args.id) for s in elegidos}
            for s, f in futuros.items():
                try:
                    (medidas[s], tam), orden[s] = f.result(), orden[s].result()
                    gfx_tam = gfx_tam or tam
                    if tam != gfx_tam:          # Cps1Juego lleva uno solo
                        raise ErrorHerramienta("%s: su región de gráficos mide 0x%X y la de los demás 0x%X" % (s, tam, gfx_tam))
                except ErrorHerramienta as e:
                    errores[s] = str(e)
        if args.fallidos:
            with open(args.fallidos, "w", encoding="utf-8", newline="\n") as f:
                json.dump(errores, f, ensure_ascii=False)
        if errores:
            raise ErrorHerramienta("\n       ".join(errores.values()))
        texto = archivo(titulo, medidas, gfx_tam)
        ruta = args.salida or (None if args.set else os.path.join(RAIZ, "juegos", args.id, "src", args.id + "_juego.c"))
        if ruta:
            with open(ruta, "w", encoding="utf-8", newline="\n") as f:
                f.write(texto)
            if not args.salida:
                raras = {s: v for s, v in orden.items() if v}
                de_rarezas = os.path.join(RAIZ, "juegos", args.id, "tools", "rarezas.py")
                if raras or os.path.exists(de_rarezas):
                    os.makedirs(os.path.dirname(de_rarezas), exist_ok=True)
                    with open(de_rarezas, "w", encoding="utf-8", newline="\n") as f:
                        f.write(rarezas_en_python(raras))
                    sets_desde_ficha.main([args.id])
            print("ESCRITO %s: %d sets en %d filas" % (os.path.relpath(ruta, RAIZ) if not args.salida else ruta, len(medidas),
                                                        texto.count(".sets = ")))
        else:
            print(texto)
    except (ErrorHerramienta, OSError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
