"""Corre MAME para las pruebas y, si se le dice dónde, guarda lo que dejó: la próxima corrida igual lo toma de ahí.

De lo que tarda la batería con las ROM, cerca de una quinta parte es esperar a que MAME corra, aunque con la misma entrada siempre deja lo
mismo. Con la variable de entorno MAME_GUARDADO (una carpeta, en un disco con espacio) cada corrida queda en un archivo:

    MAME_GUARDADO/<set>/<huella>.zip

La huella sale de todo lo que decide qué deja MAME: su ejecutable, los archivos de ROM del set y de su padre, la orden, el guion de Lua y los
que carga, las variables que leen y los archivos que reciben (la configuración, un programa inventado). Si cambia cualquiera, la huella es
otra y MAME corre. Del ejecutable y de las ROM se miran el nombre, el tamaño y la fecha, no el contenido. Lo que se compara, la salida
nuestra, no entra en la huella ni se guarda: siempre se hace de nuevo.

MAME corre como si no hubiera carpeta cuando no se puede saber de qué depende: un guion que carga otro de una forma que aquí no se conoce, o una
salida fuera de la carpeta de trabajo. Y no se guarda una corrida que falló o que dijo ERROR.

Para volver a correr MAME basta quitar la variable, o borrar la carpeta entera o la del set. Lo guardado lleva datos del juego: no se versiona.

Con SETS_CON_MAME (un archivo) agrega ahí el set de cada corrida que salió bien, nueva o guardada: así sabe tools/pruebas.py cuáles corrieron.
"""
import atexit
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import zipfile
import zlib

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
FORMATO = 1                                             # si cambia cómo se guarda, lo anterior deja de servir
DE_LA_CARPETA = ("cfg", "ini", "nvram", "mame.ini")     # lo que MAME lee de donde corre, sin que nadie se lo nombre
DEL_EQUIPO = {"MAME_EXE", "MAME_ROMPATH", "MAME_GUARDADO"}
CARGA = re.compile(r"""\b(?:dofile|loadfile|loadstring|load|require)\s*[("']""")
CARGA_CONOCIDA = re.compile(r'\bdofile\(aqui \.\. "([^"]+)"\)')
CORRIDA = "corrida.json"

_cuenta = []        # una palabra por corrida: append no necesita candado
_candado = threading.Lock()


class NoSeSabe(Exception):
    """No se puede decir de qué depende lo que deja esta corrida."""


def correr(orden, carpeta, env, sets, timeout):
    """subprocess.run de MAME en `carpeta`, donde deja lo suyo, o lo que dejó una corrida igual. `orden` empieza por el ejecutable y el set, y
    lleva -rompath; `env` es el entorno entero, y `sets`, el set y su padre."""
    orden = [str(a) for a in orden]
    cual, lista = next(a for a in orden if a in sets), os.environ.get("SETS_CON_MAME")
    r = _correr(orden, cual, carpeta, env, sets, timeout)
    if lista and r.returncode == 0:
        with _candado, open(lista, "a", encoding="utf-8") as f:
            f.write(cual + "\n")
    return r


def _correr(orden, cual, carpeta, env, sets, timeout):
    guardado, archivo = os.environ.get("MAME_GUARDADO"), None
    if guardado:
        try:
            clave = describir(orden, carpeta, env, sets)
            huella = hashlib.sha256(json.dumps(clave, sort_keys=True).encode()).hexdigest()
            archivo = os.path.join(guardado, cual, huella + ".zip")
        except NoSeSabe as e:
            _avisar("esta corrida de MAME no se guarda: %s" % e)
        r = archivo and recuperar(archivo, orden, carpeta)
        if r:
            _cuenta.append("guardada")
            return r
    antes = _archivos(carpeta) if archivo else None
    r = subprocess.run(orden, cwd=carpeta, env=env, timeout=timeout, capture_output=True, encoding="utf-8", errors="replace")
    if guardado:
        _cuenta.append("nueva")
    if archivo and r.returncode == 0 and "ERROR" not in r.stdout + r.stderr:
        dejo = [a for a, como in _archivos(carpeta).items() if antes.get(a) != como]
        if dejo:
            guardar(archivo, clave, r, carpeta, dejo)
    return r


# -- La huella -------------------------------------------------------------------------------------------------------------------
def describir(orden, carpeta, env, sets):
    """Todo lo que decide qué deja MAME, sin las rutas de este equipo."""
    def sin_rutas(texto):
        for ruta, nombre in ((os.path.abspath(carpeta), "<carpeta>"), (RAIZ, "<repo>")):
            for forma in (ruta, ruta.replace("\\", "/")):
                texto = texto.replace(forma, nombre)
        return texto

    orden = list(orden)
    ejecutable = orden.pop(0)
    i = orden.index("-rompath")
    rompath = orden[i + 1]
    del orden[i:i + 2]
    guiones = _guiones(orden[orden.index("-autoboot_script") + 1]) if "-autoboot_script" in orden else {}
    nombradas = set(re.findall(r'"([A-Z][A-Z0-9_]*)"', "\n".join(guiones.values())))
    variables = {v: x for v, x in env.items() if v in nombradas or v.startswith("MAME_") and v not in DEL_EQUIPO}

    recibe = {}
    for texto in orden + sorted(variables.values()):
        ruta = os.path.join(carpeta, texto)
        if os.path.isfile(ruta):
            recibe[sin_rutas(texto)] = _sha256(ruta)
        elif os.path.isabs(texto) and not _dentro(texto, carpeta):
            raise NoSeSabe("usa %s, que está fuera de su carpeta" % texto)
    for nombre in DE_LA_CARPETA:
        ruta = os.path.join(carpeta, nombre)
        for a in _archivos(ruta) if os.path.isdir(ruta) else [ruta] if os.path.isfile(ruta) else []:
            recibe[sin_rutas(os.path.abspath(a))] = _sha256(a)
    return {"formato": FORMATO, "mame": _como_es(ejecutable), "roms": _roms(rompath, sets), "orden": [sin_rutas(a) for a in orden],
            "guiones": {sin_rutas(r): hashlib.sha256(t.encode()).hexdigest() for r, t in guiones.items()},
            "variables": {v: sin_rutas(x) for v, x in variables.items()}, "recibe": recibe}


def _guiones(ruta):
    """{ruta: texto} del guion y de los que carga."""
    vistos, pendientes = {}, [ruta]
    while pendientes:
        r = os.path.abspath(pendientes.pop())
        if r in vistos:
            continue
        try:
            with open(r, encoding="utf-8") as f:
                vistos[r] = f.read()
        except OSError as e:
            raise NoSeSabe("no se puede leer el guion %s (%s)" % (r, e))
        carga = CARGA_CONOCIDA.findall(vistos[r])
        if len(carga) != len(CARGA.findall(vistos[r])):
            raise NoSeSabe('%s carga otro guion de una forma que no es dofile(aqui .. "ruta")' % r)
        pendientes += [os.path.join(os.path.dirname(r), c) for c in carga]
    return vistos


def _roms(rompath, sets):
    """Cómo son los archivos de ROM de esos sets. Se buscan por su nombre: una carpeta de ROM puede tener miles y tardar minutos en listarse."""
    res = set()
    for carpeta in rompath.split(";"):
        donde = [os.path.join(carpeta, s) for s in sets]
        if os.path.basename(os.path.normpath(carpeta)) in sets:
            donde.append(carpeta)
        for d in donde:
            rutas = [d + ".zip", d + ".7z"] + ([os.path.join(d, n) for n in os.listdir(d)] if os.path.isdir(d) else [])
            res.update(_como_es(r) for r in rutas if os.path.isfile(r))
    if not res:
        raise NoSeSabe("no están las ROM de %s en %s" % (", ".join(sorted(sets)), rompath))
    return sorted(res)


def _como_es(ruta):
    e = os.stat(ruta)
    return "%s %d %d" % (os.path.basename(ruta), e.st_size, e.st_mtime_ns)


def _sha256(ruta):
    with open(ruta, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def _dentro(ruta, carpeta):
    ruta, carpeta = (os.path.normcase(os.path.abspath(r)) for r in (ruta, carpeta))
    return ruta == carpeta or ruta.startswith(carpeta + os.sep)


def _archivos(carpeta):
    """{ruta: (tamaño, fecha)} de todo lo que hay en ella."""
    res = {}
    for d, _, nombres in os.walk(carpeta):
        for n in nombres:
            e = os.stat(os.path.join(d, n))
            res[os.path.join(d, n)] = e.st_size, e.st_mtime_ns
    return res


# -- Lo guardado -----------------------------------------------------------------------------------------------------------------
def recuperar(archivo, orden, carpeta):
    """Deja en la carpeta lo que dejó aquella corrida y da su resultado, o None si no está o está dañada."""
    try:
        with zipfile.ZipFile(archivo) as z:
            corrida = json.loads(z.read(CORRIDA).decode())
            for n in z.namelist():
                if n != CORRIDA:
                    destino = os.path.join(carpeta, *n.split("/")[1:])
                    os.makedirs(os.path.dirname(destino), exist_ok=True)
                    with z.open(n) as a, open(destino, "wb") as b:      # al acabar de leer, comprueba su CRC-32
                        shutil.copyfileobj(a, b, 1 << 20)
        return subprocess.CompletedProcess(orden, 0, corrida["stdout"], corrida["stderr"])
    except FileNotFoundError:
        return None
    except (OSError, EOFError, ValueError, KeyError, zipfile.BadZipFile, zlib.error) as e:
        _avisar("no sirve %s y MAME corre otra vez: %s" % (archivo, e))
        return None


def guardar(archivo, clave, r, carpeta, dejo):
    """Con otro nombre hasta que está completo: si se corta, o dos pruebas guardan lo mismo a la vez, nadie lee uno a medias."""
    temporal = None
    try:
        os.makedirs(os.path.dirname(archivo), exist_ok=True)
        cual, temporal = tempfile.mkstemp(suffix=".tmp", dir=os.path.dirname(archivo))
        os.close(cual)
        with zipfile.ZipFile(temporal, "w", zipfile.ZIP_DEFLATED, compresslevel=1) as z:
            z.writestr(CORRIDA, json.dumps({"clave": clave, "stdout": r.stdout, "stderr": r.stderr}, indent=1, sort_keys=True))
            for a in dejo:
                z.write(a, "dejo/" + os.path.relpath(a, carpeta).replace(os.sep, "/"))
        os.replace(temporal, archivo)
    except OSError as e:
        _avisar("no se pudo guardar lo que dejó MAME: %s" % e)
        if temporal and os.path.exists(temporal):
            os.remove(temporal)


def _avisar(texto):
    print("mame_guardado: " + texto, file=sys.stderr, flush=True)


@atexit.register
def _resumen():
    if _cuenta:
        _avisar("%d corridas de MAME tomadas de lo guardado y %d nuevas" % (_cuenta.count("guardada"), _cuenta.count("nueva")))
