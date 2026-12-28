"""Piezas comunes de las herramientas de alta de un juego.

Datos de MAME (`mame -listxml`), formato de `ficha.md` y de `ESTADO.md`. El flujo completo está en
docs/ALTA-JUEGO.md. Solo biblioteca estándar; Python 3.8 o posterior.
"""
import os
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from collections import namedtuple

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dips  # noqa: E402

PENDIENTE = "POR COMPLETAR"

# Campos de la ficha, en el orden del archivo, y la compuerta (0 a 7) en la que ya no puede quedar nada pendiente.
CAMPOS = (
    ("id", 0),
    ("Sets", 0),
    ("CPU principal", 1),
    ("CPU de sonido y chips", 1),
    ("Vídeo", 2),
    ("Almacenamiento", 2),
    ("Entradas", 2),
    ("Cuadro del oráculo", 2),
    ("Regiones del oráculo", 2),
    ("Procedencia", 1),
)

GATES = (
    "G0 Ficha",
    "G1 CPU y ROM",
    "G2 Arranque",
    "G3 Recompilación",
    "G4 Vídeo",
    "G5 Sonido",
    "G6 Partida",
    "G7 Cierre",
)
ESTADOS = ("pendiente", "en curso", "hecha", "acotada")
CERRADOS = ("hecha", "acotada")
# Qué compuertas deben estar cerradas antes de cerrar cada una (G4 y G5 son independientes entre sí).
PREVIAS = {0: (), 1: (0,), 2: (1,), 3: (2,), 4: (3,), 5: (3,), 6: (4, 5), 7: (6,)}

ENCABEZADO_ESTADO = "| Compuerta | Estado | Evidencia (comando y resultado) | Fecha | PR | Pendiente o acotado |"

RE_ID = re.compile(r"^[a-z0-9][a-z0-9_]*$")          # con cifra delante (1941) solo donde el id no acaba en el código C: nuevo_juego.py lo mira
RE_CRC = re.compile(r"^[0-9a-f]{8}$")
RE_SHA1 = re.compile(r"^[0-9a-f]{40}$")

Rom = namedtuple("Rom", "nombre tam crc sha1 region offset estado merge")
Maquina = namedtuple(
    "Maquina", "nombre descripcion anio fabricante driver cloneof estado_driver roms chips displays input dips devices discos"
)
Chip = namedtuple("Chip", "tipo tag nombre reloj")
Display = namedtuple("Display", "tag tipo rotate width height refresh pixclock htotal hbend hbstart vtotal vbend vbstart")
Entrada = namedtuple("Entrada", "jugadores monedas servicio controles")


class ErrorHerramienta(Exception):
    """Un fallo que se explica al usuario en una línea, sin traza."""


def cpu_principal(p):
    """El Chip de la CPU principal de una Maquina, o None."""
    cpus = [c for c in p.chips if c.tipo == "cpu"]
    return next((c for c in cpus if c.tag == "maincpu"), cpus[0] if cpus else None)


def otros_chips(p):
    """Los demás, en el orden de MAME y sin los altavoces."""
    principal = cpu_principal(p)
    return [c for c in p.chips if c is not principal and c.nombre.lower() != "speaker"]


# -- MAME ---------------------------------------------------------------------------------------------------------
def encontrar_mame(ruta=None):
    """Ruta del ejecutable de MAME: el argumento, la variable MAME_EXE o `mame` en el PATH."""
    for candidato in (ruta, os.environ.get("MAME_EXE")):
        if candidato:
            if not os.path.isfile(candidato):
                raise ErrorHerramienta("no existe el ejecutable de MAME: %s" % candidato)
            return candidato
    hallado = shutil.which("mame")
    if not hallado:
        raise ErrorHerramienta(
            "no encuentro MAME. Pasa --mame RUTA, define la variable MAME_EXE o pon `mame` en el PATH "
            "(o usa --xml con un archivo guardado de `mame -listxml`)"
        )
    return hallado


def _ejecutar_mame(mame, args):
    try:
        r = subprocess.run([mame] + list(args), stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=300)
    except (OSError, subprocess.SubprocessError) as e:
        raise ErrorHerramienta("no pude ejecutar MAME (%s): %s" % (mame, e))
    if r.returncode != 0:
        raise ErrorHerramienta("MAME terminó con código %d en %s" % (r.returncode, " ".join(args)))
    return r.stdout.decode("utf-8", errors="replace")


def mame_listxml(mame, nombres):
    return _ejecutar_mame(mame, ["-listxml"] + list(nombres))


def mame_clones(mame, padre):
    """Nombres de los clones de `padre` según `mame -listclones`."""
    texto = _ejecutar_mame(mame, ["-listclones", padre])
    clones = []
    for linea in texto.splitlines()[1:]:
        partes = linea.split()
        if len(partes) == 2 and partes[1] == padre:
            clones.append(partes[0])
    return clones


def mame_del_driver(mame, driver):
    """Los sets padre que MAME tiene en ese mismo archivo, según `-listsource` y `-listclones`."""
    clones = {x.split()[0] for x in _ejecutar_mame(mame, ["-listclones"]).splitlines()[1:] if x.strip()}
    fuentes = (x.split() for x in _ejecutar_mame(mame, ["-listsource"]).splitlines())
    return [x[0] for x in fuentes if len(x) == 2 and x[1] == driver and x[0] not in clones]


def _roms_de(m):
    """Las ROM de una máquina del XML. De las variantes de BIOS (biosset) solo entra la de fábrica: la marcada `default` o, si no la hay, la
    primera."""
    variantes = m.findall("biosset")
    fabrica = next((b for b in variantes if b.get("default") == "yes"), variantes[0]).get("name") if variantes else None
    return [
        Rom(
            r.get("name", ""),
            int(r.get("size") or 0),
            (r.get("crc") or "").lower(),
            (r.get("sha1") or "").lower(),
            r.get("region") or "",
            r.get("offset") or "",
            r.get("status") or "good",
            r.get("merge") or "",
        )
        for r in m.findall("rom")
        if r.get("bios") in (None, fabrica)
    ]


def _de_la_bios(maquinas):
    """{set: ({(tamaño, CRC)}, zip)} con lo que cada set toma de su BIOS. Es BIOS lo que un padre fusiona («merge») de su romof; sus clones
    traen lo mismo."""
    propias = {}
    for m in maquinas:
        if m.get("romof") and not m.get("cloneof"):
            propias[m.get("name")] = ({(r.tam, r.crc) for r in _roms_de(m) if r.merge}, m.get("romof"))
    return {m.get("name"): propias.get(m.get("cloneof") or m.get("name"), (set(), "")) for m in maquinas}


def _roms_del_set(m, bios):
    """Las ROM del set; las de su BIOS se llaman «neogeo/sp-s2.sp1», como las de un dispositivo: MAME las busca en neogeo.zip."""
    suyas, zip_ = bios
    return [r._replace(nombre="%s/%s" % (zip_, r.nombre), merge="") if (r.tam, r.crc) in suyas else r for r in _roms_de(m)]


def _roms_de_dispositivos(m, dispositivos):
    """Las ROM que no son del set sino de un chip suyo, como la del DSP del QSound. Se llaman «qsound/dl-1425.bin», porque MAME las busca en
    qsound.zip, y su región lleva delante la etiqueta del chip."""
    res = []
    for d in m.findall("device_ref"):
        de = dispositivos.get(d.get("name", ""))
        if de is not None:
            zip_ = de.get("romof") or de.get("name", "")
            etiqueta = d.get("tag", "").lstrip(":")
            res += [r._replace(nombre="%s/%s" % (zip_, r.nombre), region="%s:%s" % (etiqueta, r.region), merge="") for r in _roms_de(de)]
    return res


def leer_xml(texto):
    """(versión de MAME, [Maquina]) de un `-listxml`; de los dispositivos (isdevice) solo se toman sus ROM, si las tienen."""
    try:
        raiz = ET.fromstring(texto)
    except ET.ParseError as e:
        raise ErrorHerramienta("el XML de MAME no se puede leer: %s" % e)
    version = raiz.get("build") or "desconocida"
    maquinas = []
    dispositivos = {m.get("name"): m for m in raiz.findall("machine") if m.get("isdevice") == "yes" and m.find("rom") is not None}
    propios = [m for m in raiz.findall("machine") if m.get("isdevice") != "yes"]
    bios = _de_la_bios(propios)
    for m in propios:
        roms = _roms_del_set(m, bios[m.get("name")]) + _roms_de_dispositivos(m, dispositivos)
        chips = [Chip(c.get("type", ""), c.get("tag", ""), c.get("name", ""), c.get("clock") or "") for c in m.findall("chip")]
        displays = []
        for d in m.findall("display"):
            displays.append(
                Display(
                    d.get("tag", ""), d.get("type", ""), d.get("rotate", ""), d.get("width", ""), d.get("height", ""),
                    d.get("refresh", ""), d.get("pixclock", ""), d.get("htotal", ""), d.get("hbend", ""),
                    d.get("hbstart", ""), d.get("vtotal", ""), d.get("vbend", ""), d.get("vbstart", ""),
                )
            )
        inp = None
        e = m.find("input")
        if e is not None:
            controles = [
                (c.get("type", ""), c.get("player", ""), c.get("buttons", ""), c.get("ways", "")) for c in e.findall("control")
            ]
            inp = Entrada(e.get("players", ""), e.get("coins", ""), e.get("service", "no"), controles)
        try:
            interruptores = dips.de_xml(m)
        except dips.ErrorDips as e:
            raise ErrorHerramienta("%s: %s" % (m.get("name", ""), e))
        devices = [d.get("name", "") for d in m.findall("device_ref")]
        drv = m.find("driver")
        descripcion = m.findtext("description") or ""
        maquinas.append(
            Maquina(
                m.get("name", ""),
                descripcion,
                m.findtext("year") or "",
                m.findtext("manufacturer") or "",
                m.get("sourcefile") or "",
                m.get("cloneof") or "",
                drv.get("status", "") if drv is not None else "",
                roms,
                chips,
                displays,
                inp,
                interruptores,
                devices,
                len(m.findall("disk")),
            )
        )
    if not maquinas:
        raise ErrorHerramienta("el XML de MAME no trae ninguna máquina")
    return version, maquinas


# -- ficha ----------------------------------------------------------------------------------------------------------
def _fila_rom(r):
    return "| %s | %d | %s | %s | %s | %s | %s | %s |" % (
        r.nombre, r.tam, r.crc or "-", r.sha1 or "-", r.region or "-", r.offset or "-", r.estado, r.merge or "-",
    )


ENCABEZADO_ROMS = (
    "| Archivo | Tamaño | CRC-32 | SHA-1 | Región | Desplazamiento | Estado | merge |",
    "|---|---|---|---|---|---|---|---|",
)

_RE_ENCABEZADO_SET = re.compile(r"^### (\S+) \((padre|clon de (\S+))\)\s*$")


def parsear_ficha(texto):
    """Ficha leída: (titulo, {campo: texto}, {set: (padre o None, [Rom])}, [errores de forma])."""
    titulo = None
    campos = {}
    actual = None
    errores = []
    for linea in texto.splitlines():
        if linea.startswith("# ") and titulo is None:
            titulo = linea[2:].strip()
        elif linea.startswith("## "):
            actual = linea[3:].strip()
            if actual in campos:
                errores.append("el campo «%s» aparece más de una vez" % actual)
            campos[actual] = []
        elif actual is not None:
            campos[actual].append(linea)
    campos = {k: "\n".join(v).strip("\n") for k, v in campos.items()}
    sets = {}
    cuerpo = campos.get("Sets", "")
    actual_set = None
    for linea in cuerpo.splitlines():
        m = _RE_ENCABEZADO_SET.match(linea)
        if m:
            actual_set = m.group(1)
            sets[actual_set] = (m.group(3), [])
            continue
        if actual_set is None or not linea.startswith("|"):
            continue
        celdas = [c.strip() for c in linea.strip().strip("|").split("|")]
        if celdas[0] in ("Archivo", "") or set(celdas[0]) <= set("-"):
            continue
        if len(celdas) != 8:
            errores.append("fila de ROM mal formada en %s: %s" % (actual_set, linea.strip()))
            continue
        try:
            tam = int(celdas[1])
        except ValueError:
            errores.append("tamaño que no es un número en %s: %s" % (actual_set, celdas[0]))
            continue
        crc = "" if celdas[2] == "-" else celdas[2]
        sha1 = "" if celdas[3] == "-" else celdas[3]
        sets[actual_set][1].append(
            Rom(celdas[0], tam, crc, sha1, "" if celdas[4] == "-" else celdas[4], "" if celdas[5] == "-" else celdas[5],
                celdas[6], "" if celdas[7] == "-" else celdas[7])
        )
    return titulo, campos, sets, errores


FilaSet = namedtuple("FilaSet", "set padre anio fabricante jugadores botones titulo")
ENCABEZADO_SETS = (
    "| Set | Padre | Año | Fabricante | Jugadores | Botones | Título |",
    "|---|---|---|---|---|---|---|",
)


def fila_de_set(m):
    """La fila de una Maquina en la tabla de sets de la ficha. Lo que MAME no dice queda como «?». Un control sin `buttons` no tiene
    ninguno, como la palanca de Pac-Man."""
    botones = [int(b or 0) for _, _, b, _ in (m.input.controles if m.input else [])]
    jugadores = (m.input.jugadores if m.input else "") or "?"
    return FilaSet(m.nombre, m.cloneof or None, m.anio or "?", m.fabricante or "?", jugadores, str(max(botones)) if botones else "?",
                   m.descripcion or "?")


def escribir_fila_set(f):
    return "| %s | %s | %s | %s | %s | %s | %s |" % (f.set, f.padre or "-", f.anio, f.fabricante, f.jugadores, f.botones, f.titulo)


def tabla_de_sets(cuerpo):
    """({set: FilaSet}, [errores de forma]) de la tabla que abre «Sets», antes de los archivos del primero."""
    filas = {}
    errores = []
    for linea in cuerpo.splitlines():
        if linea.startswith("### "):
            break
        if not linea.startswith("|"):
            continue
        celdas = [c.strip() for c in linea.strip().strip("|").split("|")]
        if celdas[0] == "Set" or set(celdas[0]) <= set("-"):
            continue
        if len(celdas) != 7 or not all(celdas):
            errores.append("fila de la tabla de sets mal formada: %s" % linea.strip())
            continue
        f = FilaSet(celdas[0], None if celdas[1] == "-" else celdas[1], *celdas[2:])
        if f.set in filas:
            errores.append("el set %s aparece más de una vez en la tabla de sets" % f.set)
        if not (f.jugadores.isdigit() and f.botones.isdigit()):
            errores.append("la tabla de sets no dice cuántos jugadores o botones tiene %s" % f.set)
        filas[f.set] = f
    return filas, errores


# Las IRQ y el perro guardián, en «Vídeo»: una línea por cada uno, con las mismas palabras que escribe <id>run --describir
_RE_IRQ = re.compile(r"^- IRQ de nivel ([1-7])(?: en la línea (\d+), hasta que (la CPU la atiende|el juego la reconoce)|, que (pide un chip de la placa))\.",
                     re.MULTILINE)
_RE_PERRO = re.compile(r"^- Perro guardián de ([\d.]+ (?:s|cuadros))\.", re.MULTILINE)


def tiempo_de_ficha(cuerpo):
    """({nivel: (línea, quién suelta la IRQ)}, el plazo del perro guardián («3 s» o «16 cuadros») o None) del campo «Vídeo». La que pide un
    chip no tiene línea: (None, «pide un chip de la placa»)."""
    perro = _RE_PERRO.search(cuerpo)
    return {int(n): (int(li) if li else None, quien or chip) for n, li, quien, chip in _RE_IRQ.findall(cuerpo)}, perro.group(1) if perro else None


_RE_REGION = re.compile(r"^- (?P<nombre>[a-z][a-z0-9_]*) (?P<fuente>[a-z][a-z0-9_]*) (?P<dir>[0-9a-fA-F]+) (?P<tam>[0-9a-fA-F]+)\s*$")


def regiones_de_ficha(cuerpo):
    """[(nombre, fuente, dir, tam)] de «Regiones del oráculo»; dir y tam como enteros."""
    out = []
    for linea in cuerpo.splitlines():
        m = _RE_REGION.match(linea)
        if m:
            out.append((m.group("nombre"), m.group("fuente"), int(m.group("dir"), 16), int(m.group("tam"), 16)))
    return out


# -- ESTADO.md ------------------------------------------------------------------------------------------------------
def plantilla_estado(id_):
    filas = ["# Estado de %s" % id_, "", ENCABEZADO_ESTADO, "|---|---|---|---|---|---|"]
    for i, g in enumerate(GATES):
        filas.append("| %s | %s | | | | |" % (g, "en curso" if i == 0 else "pendiente"))
    filas += [
        "",
        "Estados: `pendiente`, `en curso`, `hecha`, `acotada` (no se cumple, pero está explicada; aceptada o por aceptar).",
        "Una compuerta cerrada lleva evidencia (comando y resultado), fecha (AAAA-MM-DD) y PR. Ver docs/ALTA-JUEGO.md.",
        "",
    ]
    return "\n".join(filas)


def parsear_estado(texto):
    """([{compuerta, estado, evidencia, fecha, pr, pendiente}], [errores de forma])."""
    filas = []
    errores = []
    for n, linea in enumerate(texto.splitlines(), 1):
        if not linea.startswith("|"):
            continue
        celdas = [c.strip() for c in linea.strip().strip("|").split("|")]
        if celdas[0] == "Compuerta" or set(celdas[0]) <= set("-"):
            continue
        if len(celdas) != 6:
            errores.append("ESTADO.md línea %d: se esperaban 6 columnas y hay %d" % (n, len(celdas)))
            continue
        filas.append(dict(zip(("compuerta", "estado", "evidencia", "fecha", "pr", "pendiente"), celdas)))
    return filas, errores


# -- ROMs ----------------------------------------------------------------------------------------------------------
def zips_de_dispositivo(nombre):
    """Los .zip (sin «.zip») donde puede estar una ROM que se llama «dispositivo/archivo» (_roms_de_dispositivos), desde la carpeta de los sets: el
    que está con ellos y el que está junto a su carpeta. Vacío si es una ROM del set."""
    de = nombre.rpartition("/")[0]
    return [de, "../" + de] if de else []


def otros_nombres_de_dispositivo(nombre):
    """Con qué otros nombres se busca suelta: a secas y junto a la carpeta."""
    return [nombre.rpartition("/")[2], "../" + nombre] if "/" in nombre else []


def buscar_rom(carpeta, set_, padre, nombre):
    """Ruta del archivo de ROM (o None).

    Prueba carpeta/set, carpeta, carpeta/padre y, si no, cualquier subcarpeta directa (hay clones que comparten
    archivos con otros clones). Quien llama comprueba el CRC-32 y el SHA-1, así que un nombre repetido con otro
    contenido no pasa por bueno.
    """
    candidatos = [os.path.join(carpeta, set_, nombre), os.path.join(carpeta, nombre)]
    if padre:
        candidatos.append(os.path.join(carpeta, padre, nombre))
    for c in candidatos:
        if os.path.isfile(c):
            return c
    try:
        for sub in sorted(os.listdir(carpeta)):
            c = os.path.join(carpeta, sub, nombre)
            if os.path.isfile(c):
                return c
    except OSError:
        pass
    return None


def leer_rom_en_zips(carpeta, sets, tam, crc):
    """Bytes del archivo con ese tamaño y ese CRC-32 (en hexadecimal) dentro de carpeta/<set>.zip, en el orden de `sets` (o None).

    No mira el nombre, como el cargador de los juegos (nucleos/zip): un set «merged» guarda los clones en carpetas y algunos de sus
    archivos con otro nombre.
    """
    import zipfile
    import zlib

    for s in dict.fromkeys(sets):
        try:
            with zipfile.ZipFile(os.path.join(carpeta, s + ".zip")) as zf:
                for i in zf.infolist():
                    if i.file_size == tam and i.CRC == int(crc, 16):
                        return zf.read(i)
        except (OSError, zipfile.BadZipFile, zlib.error):
            continue
    return None


def leer_rom_zip(carpeta, set_, padre, nombre):
    """Bytes de `nombre` dentro de carpeta/set.zip, carpeta/padre.zip o, si no, cualquier .zip de la carpeta (o None)."""
    import zipfile

    zips = [z + ".zip" for z in (set_, padre) if z]
    try:
        zips += [f for f in sorted(os.listdir(carpeta)) if f.lower().endswith(".zip") and f not in zips]
    except OSError:
        pass
    for z in zips:
        ruta = os.path.join(carpeta, z)
        if os.path.isfile(ruta):
            try:
                with zipfile.ZipFile(ruta) as zf:
                    if nombre in zf.namelist():
                        return zf.read(nombre)
            except zipfile.BadZipFile:
                continue
    return None


def configurar_salida():
    """Que la salida en UTF-8 llegue bien por una tubería, también en Windows."""
    for flujo in (sys.stdout, sys.stderr):
        try:
            if not flujo.isatty():
                flujo.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass
