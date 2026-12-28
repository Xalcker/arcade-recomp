#!/usr/bin/env python3
"""Escribe juegos/<id>/src/<id>_juego.c midiendo cada set en MAME: qué cables lleva cruzados, sus mandos, sus interruptores y su vector.

    python placas/namco-pacman/tools/medir_juego.py ID --rompath RUTA [--mame RUTA] [-o ARCHIVO]

Los sets salen de su ficha.md. Lo demás se mide, sin leer el código de MAME:

  mame/medir_juego.lua     el mapa de memoria, los puertos, qué línea mueve cada mando y a dónde entran las interrupciones
  mame/volcar_regiones.lua cómo ve la placa cada ROM, que se compara con lo que hay grabado (cables.py)
  programa_del_latch       qué salida del latch enciende el sonido y cuál voltea la imagen: corre en lugar del juego y las prueba todas
  programa_de_los_sprites  para dónde se mueven y cuáles salen corridos: también en lugar del juego

Con eso escribe además mame/irq.lua y, si algún archivo no entra seguido, tools/rarezas.py. Los sets que miden igual van en la misma fila. Lo que
la placa no sabe hacer (otro mapa, otro chip, un mando que no conoce, unos cables que no se entienden) es un error que lo nombra, y no se escribe
nada. Con MAME_GUARDADO, lo que deja MAME no se repite. Solo biblioteca estándar.
"""
import argparse
import array
import collections
import concurrent.futures
import io
import json
import os
import re
import sys
import tempfile
import wave

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAIZ = os.path.dirname(os.path.dirname(PLACA))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tests"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tools"))
sys.path.insert(0, os.path.join(RAIZ, "tools", "oraculo"))
import cables  # noqa: E402
import comun  # noqa: E402
import mame_guardado  # noqa: E402
import oraculo  # noqa: E402
import sets_desde_ficha  # noqa: E402
from comun import ErrorHerramienta  # noqa: E402

regiones = sets_desde_ficha.modulo_de(os.path.join(PLACA, "tools", "regiones.py"))
FIRMA = "Lo escribió placas/namco-pacman/tools/medir_juego.py"

# El mapa del Z80: primera y última dirección, espejo, y si se lee y se escribe. Son las filas de la ficha de Pac-Man, medidas en MAME
ROM = {("0000-3fff", "8000", "rom", "none")}
ROM_ALTA = {("0000-3fff", "0000", "rom", "none"), ("8000-bfff", "0000", "rom", "none")}
MAPA = {
    ("4000-43ff", "a000", "ram", "delegate"), ("4400-47ff", "a000", "ram", "delegate"), ("4c00-4fef", "a000", "ram", "ram"),
    ("4ff0-4fff", "a000", "ram", "ram"), ("5000-5007", "af38", "none", "delegate"), ("50c0-50c0", "af3f", "none", "delegate"),
    ("5000-5000", "af3f", "port", "none"), ("5040-5040", "af3f", "port", "none"), ("5080-5080", "af3f", "port", "none"),
    ("50c0-50c0", "af3f", "port", "none"),
}
# Las que no hacen nada, y por eso da igual si están: lo que se lee en 0x4800 se mide aparte
SIN_CHIP = {("4800-4bff", "a000", "delegate", "nop"), ("5070-507f", "af00", "none", "nop"), ("5080-5080", "af3f", "none", "nop")}
# El sonido y la posición de los sprites pueden ir en otro lugar de 0x5040-0x50BF: los que se escriben, con su tamaño
SONIDO, SPRITES = (0x20, "delegate"), (0x10, "ram")
DE_PACMAN_MAPA = (0x40, 0x60, 0xBF, 0, 1, 3, 3, 0)        # los campos de PacMapa, en su orden
SIN_SALIDA = 0xFF
PUERTO_VECTOR = {("0000-0000", "0000", "none", "delegate")}
CHIPS = {"Zilog Z80", "74LS259 Addressable Latch", "Watchdog Timer", "gfxdecode", "palette", "Video Screen", "Speaker", "Namco WSG"}
# Las regiones que la placa lee, y los tramos que ve de cada una
TRAMOS = {"rom": ("maincpu", 0xC000), "gfx1": ("gfx1", 0x2000), "proms": ("proms", 0x120), "namco": ("namco", 0x200)}
REGION_C = {"rom": "PAC_REG_PROG", "gfx1": "PAC_REG_GFX", "proms": "PAC_REG_PROMS", "namco": "PAC_REG_ONDAS"}
BLOQUE = 0x800                      # el trozo más chico de un archivo que puede ir a otro sitio
PALANCA = ("Up", "Left", "Right", "Down")
Medida = collections.namedtuple("Medida", "dsw mandos rom_alta tramos vector im2 trozos a_la_vez mapa", defaults=[DE_PACMAN_MAPA])


# -- Correr MAME ---------------------------------------------------------------------------------------------------------------
def medir_en_mame(mame, rompath, set_, padre, guion, archivos, mas=(), **entorno):
    """{archivo: sus bytes} de lo que deja un guion de la placa (o el de esa ruta) con ese set."""
    with tempfile.TemporaryDirectory() as d:
        orden = [mame, set_, "-rompath", rompath, "-noreadconfig", "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                 "-autoboot_delay", "0", "-autoboot_script", os.path.join(PLACA, "mame", guion), "-seconds_to_run", "120", *mas]
        limpio = {c: v for c, v in os.environ.items() if not c.startswith("MAME_")}
        r = mame_guardado.correr(orden, d, dict(limpio, MAME_SALIDA=os.path.join(d, "s"), **entorno), {set_, padre}, 600)
        res = {}
        for n in archivos:
            ruta = os.path.join(d, n)
            if not os.path.exists(ruta):
                raise ErrorHerramienta("%s: MAME no escribió %s con %s: %s" % (set_, n, guion, (r.stdout + r.stderr).strip()[-600:]))
            with open(ruta, "rb") as f:
                res[n] = f.read()
        return res


# -- Lo que dice medir_juego.lua -------------------------------------------------------------------------------------------------
def leer_medida(texto):
    """({espacio: {filas del mapa}}, {chips}, {puerto: valor}, {nombre del mando: [(puerto, máscara)]}, im1, [(escrito, entrada, rutina, veces)]).
    Lo que se lee donde no hay ningún chip va con los puertos, como «nadie», y cuántas veces parpadeó cada salida del latch, como «latch»."""
    mapa, chips, puertos, mandos, im1, im2 = collections.defaultdict(set), set(), {"latch": {}}, collections.defaultdict(list), 0, []
    for linea in texto.splitlines():
        que, _, resto = linea.partition(" ")
        if que == "mapa":
            espacio, *fila = resto.split()
            mapa[espacio].add(tuple(fila))
        elif que == "chip":
            chips.add(resto.partition(" ")[2])
        elif que == "puerto":
            nombre, valor = resto.split()
            puertos[nombre] = int(valor, 16)
        elif que == "contesta":
            puertos[que] = resto
        elif que == "nadie":
            puertos[que] = int(resto, 16)
        elif que == "latch":
            salida, veces = resto.split()
            puertos[que][int(salida)] = int(veces)
        elif que == "mando":
            puerto, mascara, nombre = resto.split(" ", 2)
            mandos[nombre].append((puerto, int(mascara, 16)))
        elif que == "im1":
            im1 = int(resto)
        elif que == "im2":
            escrito, entrada, rutina, veces = resto.split()
            im2.append((int(escrito, 16), int(entrada, 16), int(rutina, 16), int(veces)))
    return dict(mapa), chips, puertos, dict(mandos), im1, im2


def mapa_de(mapa, chips, maquina):
    """(si hay otros 16 KB en 0x8000, dónde empieza el sonido, dónde la posición de los sprites). Un error si el mapa o los chips no son los de la
    placa. `maquina` es la fila «chip» de la raíz."""
    programa = mapa.get("program", set())
    alta = ROM_ALTA <= programa
    raras = (programa - SIN_CHIP) ^ (MAPA | (ROM_ALTA if alta else ROM))
    donde = []
    for tam, escribe in (SONIDO, SPRITES):
        filas = [f for f in raras & programa for a, b in [[int(x, 16) for x in f[0].split("-")]]
                 if f[1:] == ("af00", "none", escribe) and b - a + 1 == tam and 0x5040 <= a <= 0x50C0 - tam and a % tam == 0]
        if len(filas) == 1:
            donde.append(int(filas[0][0][2:4], 16))
            raras -= set(filas)
    if raras or len(donde) != 2:
        raras = raras or {("5040-50bf", "el sonido o la posición de los sprites")}
        raise ErrorHerramienta("su mapa no es el de Pac-Man: %s" % "; ".join(
            "%s %s" % ("sobra" if f in programa else "falta", " ".join(f)) for f in sorted(raras)[:6]))
    if mapa.get("io", set()) not in (PUERTO_VECTOR, set()):      # con IM 1 puede no haber puerto del vector
        raise ErrorHerramienta("sus puertos no son los de Pac-Man: %s" % "; ".join(" ".join(f) for f in sorted(mapa.get("io", set()))))
    if set(mapa) - {"program", "io"}:
        raise ErrorHerramienta("su Z80 lee por otro camino: %s" % ", ".join(sorted(set(mapa) - {"program", "io"})))
    otros = chips - CHIPS - {maquina}
    if otros:
        raise ErrorHerramienta("chips que la placa no tiene: %s" % ", ".join(sorted(otros)))
    return (alta, *donde)


def salida_de_la_irq(veces):
    """La salida del latch que abre la IRQ: la que su rutina apaga y enciende en cada cuadro."""
    orden = sorted(veces.values())
    if not orden or orden[-1] == 0 or orden[-2:].count(orden[-1]) > 1:
        raise ErrorHerramienta("no se sabe con qué salida del latch abre la IRQ: %s" % veces)
    return max(veces, key=veces.get)


# Lo que dura cada paso de los programas de prueba, en fotogramas, y cada cuánto se guarda la imagen
PASO, CADA = 15, 5


class Programa:
    """Un programa para el Z80 que corre en lugar del juego. Empieza con la memoria a cero."""

    def __init__(self):
        self.pasos, self.m = 0, bytearray.fromhex("F3 31 C0 4F"                                 # di / ld sp,4FC0
                                                  "21 00 40 01 F0 0F 36 00 23 0B 78 B1 20 F8")  # de 4000 a 4FEF, a cero
        for i in range(8):
            self.pon(0x5000 + i, 0)

    def pon(self, a, v):
        self.m.extend((0x3E, v, 0x32, a & 0xFF, a >> 8))                        # ld a,v / ld (a),a

    def paso(self):
        """Espera PASO fotogramas, tocando al perro guardián."""
        vueltas = PASO * 50688 // 37                                            # un fotograma dura 50 688 ciclos y cada vuelta, 37
        self.m.extend((0x11, vueltas & 0xFF, vueltas >> 8))                     # ld de,vueltas
        desde = len(self.m)                                                     # ld (50C0),a / dec de / ld a,d / or e / jp nz,desde
        self.m.extend((0x32, 0xC0, 0x50, 0x1B, 0x7A, 0xB3, 0xC2, desde & 0xFF, desde >> 8))
        self.pasos += 1

    def correr(self, mame, rompath, set_, padre):
        """Lo corre en MAME: ([el PNG de cada paso], el WAV)."""
        with tempfile.TemporaryDirectory() as d:
            ruta = os.path.join(d, "programa.bin")
            with open(ruta, "wb") as f:
                f.write(self.m + b"\x18\xFE")
            # El primer paso empieza unos 4 fotogramas tarde, por lo que tarda en limpiar la memoria
            capturas = ["snap/%s/%04d.png" % (set_, (PASO * (i + 1)) // CADA - 1) for i in range(self.pasos)]
            r = medir_en_mame(mame, rompath, set_, padre, os.path.join(RAIZ, "placas", "comun", "mame", "programa.lua"), ["s.wav"] + capturas,
                              ("-norotate", "-wavwrite", "s.wav"), MAME_PROGRAMA=ruta, MAME_CADA=str(CADA), MAME_CUADROS=str(PASO * (self.pasos + 1)))
        return [r[c] for c in capturas], r["s.wav"]


def programa_del_latch(sonido):
    """Deja puestos una imagen y un tono y prueba las ocho salidas del latch: un paso sin ninguna, y luego cada una, uno en 1 y otro en 0."""
    p = Programa()
    pon, esperar = p.pon, p.paso
    p.m.extend(bytes.fromhex("21 40 40 06 00 7D 77 CB D4 E6 1F 77 CB 94 23 10 F4"))     # 256 losetas distintas, con todas las paletas
    for i in range(0x20):
        pon(0x5000 + sonido + i, 0)
    # Las tres voces, cada una con otra onda: la de alguna puede ser plana
    for onda, tono, volumen in ((0x05, 0x13, 0x15), (0x0A, 0x18, 0x1A), (0x0F, 0x1D, 0x1F)):
        for r, v in ((onda, 1 + onda // 5), (tono, 1), (volumen, 0xF)):
            pon(0x5000 + sonido + r, v)
    esperar()
    for i in range(8):
        for v in (1, 0):
            pon(0x5000 + i, v)
            esperar()
    return p


def salidas(suena, imagenes):
    """(la que enciende el sonido, la que voltea la imagen), de lo que se oye y se ve en cada paso del programa: primero sin ninguna, y luego cada
    una encendida y apagada. SIN_SALIDA: ninguna."""
    def cual(que, pasos):
        otras = [i for i in range(8) if pasos[1 + 2 * i] != pasos[0]]
        if len(otras) > 1 or any(pasos[2 + 2 * i] != pasos[0] for i in range(8)):
            raise ErrorHerramienta("no se entiende qué salida del latch %s" % que)
        return otras[0] if otras else SIN_SALIDA
    altavoz = cual("enciende el sonido", suena)
    if altavoz == SIN_SALIDA and not suena[0] or altavoz != SIN_SALIDA and suena[0]:
        raise ErrorHerramienta("ninguna salida del latch enciende el sonido")
    return altavoz, cual("voltea la imagen", imagenes)


def medir_salidas(mame, rompath, set_, padre, sonido):
    imagenes, wav = programa_del_latch(sonido).correr(mame, rompath, set_, padre)
    with wave.open(io.BytesIO(wav)) as w:
        a, un_cuadro = array.array("h", w.readframes(w.getnframes())), w.getframerate() * w.getnchannels() / 60.606061
    trozo = lambda i: a[int((PASO * i + 9) * un_cuadro):int((PASO * i + 14) * un_cuadro)]
    return salidas([len(set(trozo(i))) > 1 for i in range(17)], imagenes)


def sprite_visible(gfx, proms):
    """(forma, paleta) del sprite con más píxeles que se ven, con la paleta que más enseña."""
    pixeles = lambda b: ((b >> (7 - x) & 1) << 1 | b >> (3 - x) & 1 for x in range(4))
    cuantos = lambda f: collections.Counter(p for b in gfx[0x1000 + 64 * f:0x1040 + 64 * f] for p in pixeles(b))
    formas = [cuantos(f) for f in range(64)]
    se_ve = lambda p, k: proms[0x20 + 4 * p + k] & 0xF and proms[proms[0x20 + 4 * p + k] & 0xF]
    vistos, forma, paleta = max((sum(formas[f][k] for k in (1, 2, 3) if se_ve(p, k)), f, p) for f in range(64) for p in range(32))
    if not vistos:
        raise ErrorHerramienta("ningún sprite se ve: no se sabe para dónde se mueven")
    return forma, paleta


def programa_de_los_sprites(sprites, forma, paleta):
    """Un paso sin ninguno, uno con cada sprite solo en el mismo sitio y dos con el último movido, en X y en Y."""
    p = Programa()
    for i in range(8):
        p.pon(0x4FF0 + 2 * i, forma << 2)
        p.pon(0x4FF1 + 2 * i, paleta)
        p.pon(0x5000 + sprites + 2 * i, 0)
        p.pon(0x5001 + sprites + 2 * i, 0)
    p.paso()
    for i, y, x in [(i, 128, 128) for i in range(8)] + [(7, 128, 136), (7, 136, 128)]:
        p.pon(0x5000 + sprites + 2 * i, y)
        p.pon(0x5001 + sprites + 2 * i, x)
        p.paso()
        p.pon(0x5000 + sprites + 2 * i, 0)
        p.pon(0x5001 + sprites + 2 * i, 0)
    return p


def como_salen(esquinas):
    """(corridos, girados), de dónde se vio cada sprite en los pasos del programa: [(x, y)] de los ocho en el mismo sitio, y del último movido."""
    desde = lambda e: (e[0] - esquinas[7][0], e[1] - esquinas[7][1])
    corridos = sum(desde(e) != (0, 0) for e in esquinas[:8])
    movido = desde(esquinas[8]), desde(esquinas[9])
    girados = {((-8, 0), (0, 8)): 0, ((8, 0), (0, -8)): 1}.get(movido)
    if girados is None or any(desde(e) != (0, 1) for e in esquinas[:corridos]) or girados and corridos:
        raise ErrorHerramienta("no se entiende dónde salen los sprites: %s" % esquinas)
    return corridos, girados


def medir_sprites(mame, rompath, set_, padre, sprites, visto):
    imagenes, _ = programa_de_los_sprites(sprites, *sprite_visible(visto["gfx1"], visto["proms"])).correr(mame, rompath, set_, padre)
    with tempfile.TemporaryDirectory() as d:
        fotos = []
        for i, png in enumerate(imagenes):
            with open(os.path.join(d, "%d.png" % i), "wb") as f:
                f.write(png)
            fotos.append(oraculo.leer_png(f.name))
    ancho, _, nada = fotos[0]
    esquinas = []
    for _, _, rgb in fotos[1:]:
        otros = [i // 3 for i, (a, b) in enumerate(zip(rgb, nada)) if a != b]
        if not otros:
            raise ErrorHerramienta("un sprite no se ve donde se puso")
        esquinas.append((min(i % ancho for i in otros), min(i // ancho for i in otros)))
    return como_salen(esquinas)


def mandos_de(puertos, mandos, jugadores):
    """(los campos de PacMandos, si juegan los dos a la vez). Un error si hay un mando que la placa no conoce."""
    linea = {"IN0": 0, "IN1": 8}

    def uno(nombre):
        sitios = [m << linea[p] for p, m in mandos.get(nombre, []) if p in linea]
        if len(sitios) > 1:
            raise ErrorHerramienta("«%s» está en %d sitios" % (nombre, len(sitios)))
        return sitios[0] if sitios else 0
    for j in range(jugadores):
        for i, direccion in enumerate(PALANCA):
            nombre = "P%d %s" % (j + 1, direccion)
            if uno(nombre) != 1 << i << 8 * j:
                raise ErrorHerramienta("«%s» no va donde la placa sabe: %s" % (nombre, mandos.get(nombre, "no está")))
    conocidos = re.compile(r"P[12] (Up|Down|Left|Right|Button 1)$|Coin [1-4]$|Service [12]$|[12] Players? Start$|Tilt")
    otros = sorted(n for n in mandos if re.match(r"P\d |Coin |Paddle|Trackball|Dial|Lightgun|Pedal|\d Players? Start", n) and not conocidos.match(n))
    if otros:
        raise ErrorHerramienta("mandos que la placa no tiene: %s" % ", ".join(otros))
    if "IN0" not in puertos or "IN1" not in puertos or "DSW1" not in puertos:
        raise ErrorHerramienta("sus puertos no se llaman IN0, IN1 y DSW1: %s" % ", ".join(sorted(puertos)))
    campos = {"reposo": puertos["IN0"] | puertos["IN1"] << 8, "boton": (uno("P1 Button 1"), uno("P2 Button 1")),
              "moneda": (uno("Coin 1"), uno("Coin 2")), "credito": uno("Service 1"), "start": (uno("1 Player Start"), uno("2 Players Start")),
              "prueba": uno("Service Mode"), "mesa": uno("Cabinet"), "tableros": uno("Rack Test (Cheat)")}
    # Sin Start y sin mueble de mesa, el segundo mando no puede ser para turnarse
    a_la_vez = jugadores > 1 and not any(campos["start"]) and "Cabinet" not in mandos
    return campos, a_la_vez


def vector_de(im1, im2):
    """(lo que la placa cambia al escribir el vector, las entradas de la tabla, la de cada cuadro), o ((), (), 0) con IM 1."""
    if not im2:
        if not im1:
            raise ErrorHerramienta("no se vio entrar ninguna interrupción")
        return (), (), 0
    cambios = {}
    for escrito, entrada, _, _ in im2:
        if cambios.setdefault(escrito, entrada & 0xFF) != entrada & 0xFF:
            raise ErrorHerramienta("con el vector 0x%02X entra por dos sitios" % escrito)
    distintos = tuple(sorted((a, b) for a, b in cambios.items() if a != b))
    if len(distintos) > 2:
        raise ErrorHerramienta("la placa cambia %d vectores y en un perfil caben 2" % len(distintos))
    return distintos, tuple(e for _, e, _, _ in im2), max(im2, key=lambda x: x[3])[1]


# -- Las ROM ---------------------------------------------------------------------------------------------------------------------
def leer_roms(rompath, set_, padre, roms):
    """{nombre: bytes} de los archivos del set que la placa usa, sueltos o en los zip del rompath."""
    res = {}
    for r in roms:
        if r.region not in regiones.REGIONES or r.estado == "nodump":
            continue
        for carpeta in rompath.split(";"):
            datos = comun.leer_rom_en_zips(carpeta, [set_, padre], r.tam, r.crc)
            if datos is None:
                ruta = next((x for x in (comun.buscar_rom(carpeta, set_, padre, n) for n in (r.nombre, r.merge) if n) if x), None)
                if ruta and os.path.getsize(ruta) == r.tam:
                    with open(ruta, "rb") as f:
                        datos = f.read()
            if datos is not None:
                break
        else:
            raise ErrorHerramienta("falta el archivo %s" % r.nombre)
        res[r.nombre] = datos
    return res


def armar(filas, archivos):
    """Las regiones con lo que hay grabado, como las deja el cargador antes de enderezar los cables."""
    res = {region: bytearray(tam) for region, tam in TRAMOS.values()}
    for r, region, _, _, desde, largo, desp in filas:
        res[region][desp:desp + largo] = archivos[r.nombre][desde:desde + largo]
    return res


def recolocar(roms, archivos, visto):
    """{archivo: ((desde, largo, dónde), ...)} de los archivos del programa o de los gráficos que MAME no carga seguidos. Se buscan los bloques
    de la región que no están donde irían, y solo se acepta si todo queda en su sitio."""
    res = {}
    for salida, (region, tam) in TRAMOS.items():
        suyos = [r for r in roms if r.region == region and r.nombre in archivos and r.tam >= BLOQUE]
        derecho = armar(regiones.filas(suyos, {}), archivos)[region]
        if bytes(derecho) == visto[salida][:tam]:
            continue
        sitios = {}
        for a in range(0, tam, BLOQUE):
            bloque = visto[salida][a:a + BLOQUE]
            if len(bloque) < BLOQUE or not any(bloque) or (region == "maincpu" and 0x4000 <= a < 0x8000):
                continue
            donde = [(r.nombre, d) for r in suyos for d in range(0, r.tam, BLOQUE) if archivos[r.nombre][d:d + BLOQUE] == bloque]
            if not donde:
                break
            # Si el bloque está repetido, se prefiere el que ya estaba en su sitio y el del archivo que va por ahí
            sitios[a] = min(donde, key=lambda x: (next(int(r.offset or "0", 16) + x[1] != a for r in suyos if r.nombre == x[0]), x))
        else:
            for a, (nombre, d) in sorted(sitios.items()):
                trozos = res.setdefault(nombre, [])
                if trozos and trozos[-1][0] + trozos[-1][1] == d and trozos[-1][2] + trozos[-1][1] == a:
                    trozos[-1][1] += BLOQUE
                else:
                    trozos.append([d, BLOQUE, a])
    # Un archivo que de todos modos entra seguido no es una rareza
    for r in roms:
        if r.nombre in res:
            fila = regiones.filas([r], {})[0]
            if res[r.nombre] == [[fila[4], fila[5], fila[6]]]:
                del res[r.nombre]
    return {n: tuple(tuple(t) for t in v) for n, v in res.items()}


def rom_de(roms, archivos, visto, alta):
    """(los tramos con cables cruzados, los archivos que no entran seguidos)"""
    trozos = {}
    for intento in (0, 1):
        if intento:
            trozos = recolocar(roms, archivos, visto)
            if not trozos:
                break
        crudo = armar(regiones.filas(roms, {"trozos": trozos}), archivos)
        tramos, mal = [], []
        for salida, (region, tam) in TRAMOS.items():
            partes = [(0, tam)] if salida != "rom" else [(0, 0x4000), (0x8000, 0x4000)][:1 + alta]
            suyos = []
            for desde, largo in partes:
                t = cables.tramos_de(bytes(crudo[region][desde:desde + largo]), visto[salida][desde:desde + largo], desde)
                if t is None:
                    mal.append("%s en 0x%04X" % (region, desde))
                else:
                    suyos += [(salida,) + x for x in t]
            # Si los cables del primer bloque del programa valen también para el otro (o está vacío), un solo tramo
            if len(partes) == 2 and suyos and suyos[0][1:3] == (0, 0x4000) and cables.enderezar(
                    bytes(crudo[region][0x8000:]), 0x8000, suyos[0][3]) == visto[salida][0x8000:]:
                suyos = [(salida, 0, 0xC000, suyos[0][3])]
            tramos += suyos
        if not mal:
            return tuple(tramos), trozos
    raise ErrorHerramienta("no se entiende cómo ve la placa sus ROM: %s" % ", ".join(mal))


# -- Un set ------------------------------------------------------------------------------------------------------------------------
def medir_set(mame, rompath, set_, padre, roms, titulo, jugadores):
    try:
        fotos = medir_en_mame(mame, rompath, set_, padre, "medir_juego.lua", ["s"], MAME_ENTRADA="jugar")
        mapa, chips, puertos, mandos, im1, im2 = leer_medida(fotos["s"].decode("utf-8"))
        alta, *donde = mapa_de(mapa, chips, titulo)
        if "contesta" in puertos:
            raise ErrorHerramienta("lleva una protección que la placa no tiene: en 0x%s se lee %s, y el puerto %s vale %s" % tuple(
                puertos["contesta"].split()))
        campos, a_la_vez = mandos_de(puertos, mandos, jugadores)
        vector = vector_de(im1, im2)
        if im2 and "io" not in mapa:
            raise ErrorHerramienta("usa IM 2 y no tiene puerto para el vector")
        v = medir_en_mame(mame, rompath, set_, padre, "volcar_regiones.lua", ["s." + x for x in TRAMOS])
        visto = {x: v["s." + x] for x in TRAMOS}
        for x, (_, tam) in TRAMOS.items():
            if len(visto[x]) < tam:
                raise ErrorHerramienta("su región %s mide 0x%X y la placa lee 0x%X" % (x, len(visto[x]), tam))
        # Las PROM y las ondas de algunos piratas miden más de lo que la placa mira
        visto = {x: visto[x][:tam] for x, (_, tam) in TRAMOS.items()}
        tramos, trozos = rom_de(roms, leer_roms(rompath, set_, padre, roms), visto, alta)
        return Medida((puertos["DSW1"], puertos.get("DSW2", 0)), campos, alta, tramos, vector[0], vector[1:], trozos, a_la_vez,
                      (*donde, puertos["nadie"], salida_de_la_irq(puertos["latch"]), *medir_salidas(mame, rompath, set_, padre, donde[0]),
                       *medir_sprites(mame, rompath, set_, padre, donde[1], visto)))
    except ErrorHerramienta as e:
        raise ErrorHerramienta(str(e) if str(e).startswith(set_ + ":") else "%s: %s" % (set_, e))


# -- El archivo ----------------------------------------------------------------------------------------------------------------------
DE_PACMAN = {"reposo": 0xFFFF, "boton": (0, 0), "moneda": (0x0020, 0x0040), "credito": 0x0080, "start": (0x2000, 0x4000), "prueba": 0x1000,
             "mesa": 0x8000, "tableros": 0x0010}


def lineas_en_c(v):
    partes = (["PAC_IN0(0x%02X)" % (v & 0xFF)] if v & 0xFF else []) + (["PAC_IN1(0x%02X)" % (v >> 8)] if v >> 8 else [])
    return " | ".join(partes) or "0"


def mandos_en_c(nombre, m):
    campos = []
    for k, v in m.items():
        if isinstance(v, tuple):
            if any(v):
                campos.append(".%s = { %s }" % (k, ", ".join(map(lineas_en_c, v))))
        elif v or k == "reposo":
            campos.append(".%s = %s" % (k, lineas_en_c(v)))
    return "static const PacMandos %s = {\n    %s,\n};" % (nombre, ",\n    ".join(campos))


def en_lineas(sets, ancho=100):
    lineas, linea = [], ""
    for s in sets:
        if len(linea) + len(s) > ancho:
            lineas.append(linea)
            linea = ""
        linea += s + " "
    return "\n              ".join('"%s"' % x for x in lineas + [linea.rstrip()])


def archivo(titulo, medidas):
    """El texto de <id>_juego.c. `medidas` lleva el set padre primero."""
    # La entrada de cada cuadro no le importa a un set con IM 1: va en la fila de los que son como él en todo lo demás
    filas = collections.OrderedDict()
    for s, m in medidas.items():
        filas.setdefault((m.dsw, tuple(m.mandos.items()), m.mapa, m.rom_alta, m.tramos, m.vector), []).append(s)
    grupos = []
    for clave, sets in filas.items():
        cuadros = sorted({medidas[s].im2[1] & 0xFF for s in sets if medidas[s].im2[0]})
        if len(cuadros) < 2:
            grupos.append((clave, cuadros[0] if cuadros else 0, sets))
        else:
            grupos += [(clave, c, [s for s in sets if medidas[s].im2[0] and medidas[s].im2[1] & 0xFF == c]) for c in cuadros]
            sin = [s for s in sets if not medidas[s].im2[0]]
            if sin:
                grupos.append((clave, 0, sin))
    padre = next(iter(medidas))
    grupos.sort(key=lambda g: padre not in g[2])

    nombres, tablas, partes = {}, [], []

    def nombre(clase, valor, texto):
        if valor not in nombres:
            n = "%s%s" % (clase, "" if clase not in [x.split("_")[0] for x in nombres.values()] else
                          "_%d" % (sum(x.split("_")[0] == clase for x in nombres.values()) + 1))
            nombres[valor] = n
            tablas.append(texto(n))
        return nombres[valor]
    for (dsw, mandos, mapa, alta, tramos, vector), cuadro, sets in grupos:
        campos = [".dsw = { %s }" % ", ".join("0x%02X" % d for d in (dsw if dsw[1] else dsw[:1]))]
        if dict(mandos) != DE_PACMAN:
            campos.append(".mandos = &%s" % nombre("MANDOS", mandos, lambda n: mandos_en_c(n, dict(mandos))))
        if mapa != DE_PACMAN_MAPA:
            salida = lambda v: "PAC_SIN_SALIDA" if v == SIN_SALIDA else str(v)
            como = "".join(", .%s = %d" % x for x in zip(("corridos", "girados"), mapa[6:]) if x[1])
            campos.append(".mapa = &%s" % nombre("MAPA", ("mapa",) + mapa, lambda n: "static const PacMapa %s = {\n    .sonido = 0x%02X, .sprites = "
                                                 "0x%02X, .nadie = 0x%02X, .irq = %s, .altavoz = %s, .volteo = %s%s,\n};" % (
                                                     (n,) + mapa[:3] + tuple(map(salida, mapa[3:6])) + (como,))))
        if alta:
            campos.append(".rom_alta = 1")
        if tramos:
            clase = {"rom": "PROGRAMA", "gfx1": "GRAFICOS", "proms": "PROMS", "namco": "ONDAS"}
            filas_c = ["{ %s, 0x%04X, 0x%04X, &%s }" % (REGION_C[r], a, n, nombre(clase[r], c, lambda x: cables.en_c(x, c))) for r, a, n, c in tramos]
            campos.append("PAC_TRAMOS(%s)" % nombre("TRAMOS", ("tramos",) + tramos, lambda n: "static const PacTramo %s[] = {\n    %s,\n};" % (
                n, ",\n    ".join(filas_c))))
        if vector:
            campos.append(".vector = { %s }" % ", ".join("{ 0x%02X, 0x%02X }" % v for v in vector))
        if cuadro:
            campos.append(".vector_cuadro = 0x%02X" % cuadro)
        lineas, linea = [], ""
        for c in ([] if padre in sets else [".sets = " + en_lineas(sets)]) + campos:
            if linea and len(linea) + len(c) > 120:
                lineas.append(linea.rstrip())
                linea = ""
            linea += c + ", "
        partes.append("    { %s }," % "\n      ".join(lineas + [linea.rstrip(", ")]))
    entradas = sorted({e for m in medidas.values() for e in m.im2[0]})
    texto = ["/*\n * %s: lo que su placa necesita saber de cada set (placas/namco-pacman/src/pac_juego.h).\n *\n * %s midiendo cada set en MAME 0.289, sin leer su\n"
             " * código. No se edita a mano: se vuelve a medir.\n */\n#include \"pac_juego.h\"" % (titulo, FIRMA)]
    texto += tablas
    texto.append("static const PacPerfil PERFILES[] = {\n%s\n};" % "\n".join(partes))
    if entradas:
        texto.append("static const uint16_t VECTORES[] = { %s };" % ", ".join("0x%04X" % e for e in entradas))
    campos = [".perfiles = PERFILES, .n_perfiles = ROM_N(PERFILES)"]
    if entradas:
        campos.append(".vectores = VECTORES, .n_vectores = ROM_N(VECTORES)")
    if next(iter(medidas.values())).a_la_vez:
        campos.append(".a_la_vez = 1")
    texto.append("const PacJuego pac_juego = { %s };" % ",\n    ".join(campos))
    return "\n\n".join(texto) + "\n"


def irq_lua(medidas):
    """El texto de mame/irq.lua."""
    con = {s: m.im2[1] for s, m in medidas.items() if m.im2[0]}
    cabeza = "-- Dónde está la rutina de la IRQ del cuadro en el set que corre. %s,\n-- midiéndola en MAME.\n" % FIRMA
    if not con:
        return cabeza + "return { rutina = 0x38 }\n"
    if len(con) == len(medidas) and len(set(con.values())) == 1:
        return cabeza + "return { vector = 0x%04X }\n" % next(iter(con.values()))
    # Un set puede empezar con una cifra: su nombre va entre corchetes
    return cabeza + "local VECTOR = {\n%s}\nlocal v = VECTOR[emu.romname()]\nreturn v and { vector = v } or { rutina = 0x38 }\n" % "".join(
        '  ["%s"] = 0x%04X,\n' % x for x in con.items())


def rarezas_en_python(raras):
    """El texto de juegos/<id>/tools/rarezas.py."""
    filas = "".join('    "%s": {"trozos": {%s}},\n' % (s, ", ".join('"%s": (%s)' % (n, "".join("(0x%04X, 0x%X, 0x%04X), " % t for t in ts).strip())
                                                                     for n, ts in v.items())) for s, v in raras.items())
    return '"""Los archivos que no entran seguidos en cada set (placas/namco-pacman/tools/regiones.py). %s\ncomparando con ' \
           'la región que arma MAME 0.289."""\n\nRAREZAS = {\n%s}\n' % (FIRMA, filas)


def leer_ficha(id_):
    """(título, {set: (sus ROM, descripción, jugadores)} con el padre primero)"""
    with open(os.path.join(RAIZ, "juegos", id_, "ficha.md"), encoding="utf-8") as f:
        _, campos, sets, errores = comun.parsear_ficha(f.read())
    tabla, mas = comun.tabla_de_sets(campos.get("Sets", ""))
    if errores + mas:
        raise ErrorHerramienta("; ".join((errores + mas)[:3]))
    return re.sub(r" \([^()]*\)$", "", tabla[id_].titulo), {
        s: (sets[s][1], tabla[s].titulo, int(tabla[s].jugadores)) for s in sorted(sets, key=lambda s: (s != id_, s))}


def escribir(ruta, texto):
    os.makedirs(os.path.dirname(ruta), exist_ok=True)
    with open(ruta, "w", encoding="utf-8", newline="\n") as f:
        f.write(texto)


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Mide en MAME lo que la placa de Pac-Man necesita saber de un juego y escribe su <id>_juego.c.")
    ap.add_argument("id")
    ap.add_argument("--rompath", default=os.environ.get("MAME_ROMPATH"), help="el -rompath de MAME (o la variable MAME_ROMPATH)")
    ap.add_argument("--mame", help="mame.exe (o la variable MAME_EXE, o el PATH)")
    ap.add_argument("--set", action="append", help="solo estos sets (para probar; no se escribe nada sin -o)")
    ap.add_argument("-o", "--salida", help="otro archivo en vez de juegos/<id>/src/<id>_juego.c, y nada más")
    ap.add_argument("--fallidos", metavar="ARCHIVO", help="deja ahí, en JSON, qué sets no se pudieron medir y por qué (lo usa auto.py)")
    ap.add_argument("--hilos", type=int, default=max(1, (os.cpu_count() or 2) // 3))
    args = ap.parse_args(argv)
    try:
        if not args.rompath:
            raise ErrorHerramienta("falta --rompath")
        mame = comun.encontrar_mame(args.mame)
        titulo, sets = leer_ficha(args.id)
        medidas, errores = collections.OrderedDict(), {}
        with concurrent.futures.ThreadPoolExecutor(args.hilos) as hilos:
            futuros = {s: hilos.submit(medir_set, mame, args.rompath, s, args.id, *sets[s]) for s in sets if not args.set or s in args.set}
            for s, f in futuros.items():
                try:
                    medidas[s] = f.result()
                except ErrorHerramienta as e:
                    errores[s] = str(e)
        if args.fallidos:
            escribir(os.path.abspath(args.fallidos), json.dumps(errores, ensure_ascii=False))
        if errores:
            raise ErrorHerramienta("\n       ".join(errores.values()))
        texto = archivo(titulo, medidas)
        if args.salida or not args.set:
            carpeta = os.path.join(RAIZ, "juegos", args.id)
            escribir(os.path.abspath(args.salida or os.path.join(carpeta, "src", args.id + "_juego.c")), texto)
            if not args.salida:
                escribir(os.path.join(carpeta, "mame", "irq.lua"), irq_lua(medidas))
                raras, de_rarezas = {s: m.trozos for s, m in medidas.items() if m.trozos}, os.path.join(carpeta, "tools", "rarezas.py")
                if raras or os.path.exists(de_rarezas):
                    escribir(de_rarezas, rarezas_en_python(raras))
                    sets_desde_ficha.main([args.id])
            print("ESCRITO: %d sets en %d filas" % (len(medidas), texto.count(".dsw = ")))
        else:
            print(texto + "\n" + irq_lua(medidas) + "".join("%s: %s\n" % (s, m.trozos) for s, m in medidas.items() if m.trozos))
    except (ErrorHerramienta, OSError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
