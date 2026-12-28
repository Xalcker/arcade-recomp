#!/usr/bin/env python3
"""Comprueba que la carpeta de un juego cumple docs/ALTA-JUEGO.md.

    python tools/alta/validar_juego.py juegos/<id> [--roms CARPETA] [--permitir-faltantes]
                                       [--mame RUTA | --xml ARCHIVO] [--volcado ARCHIVO ...] [--estricto]

Siempre comprueba: que existan ficha.md y ESTADO.md; que la ficha tenga todos los campos y que lo que ya debe estar
completo según las compuertas cerradas no tenga POR COMPLETAR; que los sets lleven CRC-32 y SHA-1 bien formados; que
ESTADO.md tenga las ocho compuertas, con evidencia, fecha y PR en las cerradas y con el orden de dependencias; que desde G1
estén el CMakeLists.txt sobre el chasis (placas/), el README, las pruebas y juego.json, y desde G7 el driver; que la tabla de sets y
juego.json estén al día con la ficha; que no quede ningún «POR COMPLETAR (Gn)» de una compuerta cerrada; que la placa no abra ventanas ni
copie un núcleo; que no haya ROMs, código generado ni arte en la carpeta; y que los archivos tengan los finales de línea del repo.
Opcional: --roms (CRC y SHA-1 de las ROMs en disco), --mame o --xml (la ficha coincide con MAME) y --volcado (un
volcado del oráculo coincide con la ficha).
Códigos de salida: 0 sin errores (puede haber avisos), 1 con errores, 2 uso incorrecto.
Solo biblioteca estándar; Python 3.8 o posterior.
"""
import argparse
import datetime
import glob
import hashlib
import os
import re
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comun  # noqa: E402
from comun import CERRADOS, ESTADOS, GATES, PENDIENTE, PREVIAS, ErrorHerramienta  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tools"))
import sets_desde_ficha  # noqa: E402

EXTENSIONES_PROHIBIDAS = {".zip", ".7z", ".nv", ".wav", ".png", ".jpg", ".jpeg", ".gif", ".bmp"}
CARPETAS_PROHIBIDAS = {"roms", "generated"}
CARPETAS_IGNORADAS = {".git", "build", "__pycache__"}
EXTENSIONES_CRLF = {".bat", ".cmd", ".ps1"}
MAX_LISTADO = 10


class Informe:
    def __init__(self):
        self.errores = []
        self.avisos = []
        self.oks = []

    def error(self, texto):
        self.errores.append(texto)

    def aviso(self, texto):
        self.avisos.append(texto)

    def ok(self, texto):
        self.oks.append(texto)

    def imprimir(self, salida=None):
        salida = salida or sys.stdout
        for t in self.oks:
            print("OK: %s" % t, file=salida)
        for t in self.avisos:
            print("AVISO: %s" % t, file=salida)
        for t in self.errores:
            print("ERROR: %s" % t, file=salida)
        print("%d errores, %d avisos" % (len(self.errores), len(self.avisos)), file=salida)


def _leer(ruta):
    with open(ruta, "rb") as f:
        datos = f.read()
    return datos.decode("utf-8", errors="replace")


def _listado(items):
    cola = "" if len(items) <= MAX_LISTADO else " … (%d más)" % (len(items) - MAX_LISTADO)
    return "; ".join(items[:MAX_LISTADO]) + cola


# -- ESTADO.md ------------------------------------------------------------------------------------------------------
def comprobar_estado(texto, inf, hoy):
    """Revisa ESTADO.md. Devuelve el índice de la compuerta cerrada más alta (-1 si ninguna)."""
    errores_antes = len(inf.errores)
    filas, errores = comun.parsear_estado(texto)
    for e in errores:
        inf.error(e)
    nombres = [f["compuerta"] for f in filas]
    if nombres != list(GATES):
        faltan = [g for g in GATES if g not in nombres]
        sobran = [n for n in nombres if n not in GATES]
        inf.error(
            "ESTADO.md debe tener las compuertas %s, una vez cada una y en ese orden%s%s"
            % (", ".join(g.split()[0] for g in GATES),
               "; faltan: %s" % ", ".join(faltan) if faltan else "",
               "; sobran o repetidas: %s" % ", ".join(sobran) if sobran else "")
        )
        if faltan or sobran or len(nombres) != len(GATES):
            return -1
    estado = {}
    for i, f in enumerate(filas):
        g = f["compuerta"]
        if f["estado"] not in ESTADOS:
            inf.error("%s: estado «%s» no válido (usa: %s)" % (g, f["estado"], ", ".join(ESTADOS)))
            continue
        estado[i] = f["estado"]
        if f["estado"] in CERRADOS:
            if not f["evidencia"]:
                inf.error("%s está %s y no trae evidencia (comando y resultado)" % (g, f["estado"]))
            try:
                fecha = datetime.date.fromisoformat(f["fecha"])
                if fecha > hoy:
                    inf.error("%s: la fecha %s es futura" % (g, f["fecha"]))
            except ValueError:
                inf.error("%s está %s y su fecha «%s» no es AAAA-MM-DD" % (g, f["estado"], f["fecha"]))
            if not f["pr"]:
                inf.error("%s está %s y no indica PR (usa `-` si de verdad no hubo)" % (g, f["estado"]))
            elif f["pr"] == "-":
                inf.aviso("%s se cerró sin PR" % g)
            if f["estado"] == "acotada" and not f["pendiente"]:
                inf.error("%s está acotada y no explica qué difiere y por qué" % g)
    for i, st in estado.items():
        if st in CERRADOS:
            for p in PREVIAS[i]:
                if estado.get(p) not in CERRADOS:
                    inf.error("%s está %s pero %s no está cerrada" % (GATES[i], st, GATES[p]))
        elif st == "en curso":
            for p in PREVIAS[i]:
                if estado.get(p) not in CERRADOS:
                    inf.aviso("%s está en curso pero %s no está cerrada" % (GATES[i], GATES[p]))
    cerradas = [i for i, st in estado.items() if st in CERRADOS]
    if len(inf.errores) == errores_antes:
        inf.ok("ESTADO.md: 8 compuertas, %d cerradas" % len(cerradas))
    return max(cerradas) if cerradas else -1


# -- ficha ----------------------------------------------------------------------------------------------------------
def comprobar_ficha(texto, id_carpeta, cerrada, estricto, inf):
    """Revisa ficha.md. Devuelve (campos, sets, regiones) o None si no se pudo leer."""
    titulo, campos, sets, errores = comun.parsear_ficha(texto)
    for e in errores:
        inf.error("ficha.md: %s" % e)
    if titulo != "Ficha: %s" % id_carpeta:
        inf.error("ficha.md: el título es «%s» y debería ser «Ficha: %s» (el nombre de la carpeta)" % (titulo, id_carpeta))
    faltan = [c for c, _ in comun.CAMPOS if c not in campos]
    if faltan:
        inf.error("ficha.md: faltan los campos %s" % ", ".join("«%s»" % c for c in faltan))
    sobran = [c for c in campos if c not in dict(comun.CAMPOS)]
    if sobran:
        inf.aviso("ficha.md: campos que el flujo no conoce: %s" % ", ".join("«%s»" % c for c in sobran))
    if faltan:
        return None

    id_ficha = campos["id"].strip()
    if not comun.RE_ID.match(id_ficha):
        inf.error("ficha.md: «id» debe ser minúsculas, cifras y _ (es «%s»)" % id_ficha)
    elif id_ficha != id_carpeta:
        inf.error("ficha.md: «id» es «%s» y la carpeta se llama «%s»" % (id_ficha, id_carpeta))

    # sets
    padres = [n for n, (p, _) in sets.items() if p is None]
    if len(padres) != 1:
        inf.error("ficha.md: debe haber exactamente un set padre y hay %d" % len(padres))
    else:
        if padres[0] != id_carpeta:
            inf.error("ficha.md: el set padre es «%s» y el id es «%s»" % (padres[0], id_carpeta))
        for n, (p, _) in sets.items():
            if p is not None and p != padres[0]:
                inf.error("ficha.md: %s dice ser clon de %s y el padre es %s" % (n, p, padres[0]))
    tabla, errores = comun.tabla_de_sets(campos["Sets"])
    for e in errores:
        inf.error("ficha.md: %s" % e)
    if set(tabla) != set(sets):
        inf.error("ficha.md: la tabla de sets y las listas de archivos no tienen los mismos: %s"
                  % _listado(sorted(set(tabla) ^ set(sets))))
    for n in sorted(set(tabla) & set(sets)):
        if tabla[n].padre != sets[n][0]:
            inf.error("ficha.md: en la tabla de sets, el padre de %s es «%s» y en su lista de archivos es «%s»"
                      % (n, tabla[n].padre or "-", sets[n][0] or "-"))
    malos = []
    for n, (_, roms) in sets.items():
        if not roms:
            inf.error("ficha.md: el set %s no lista ninguna ROM" % n)
        vistos = set()
        for r in roms:
            if r.nombre in vistos:
                malos.append("%s/%s repetida" % (n, r.nombre))
            vistos.add(r.nombre)
            sin_dump = r.estado == "nodump"
            if r.tam <= 0:
                malos.append("%s/%s: tamaño %d" % (n, r.nombre, r.tam))
            if not sin_dump and not comun.RE_CRC.match(r.crc):
                malos.append("%s/%s: CRC-32 «%s» mal formado" % (n, r.nombre, r.crc))
            if not sin_dump and not comun.RE_SHA1.match(r.sha1):
                malos.append("%s/%s: SHA-1 «%s» mal formado" % (n, r.nombre, r.sha1))
    if malos:
        inf.error("ficha.md: ROMs con datos incorrectos: %s" % _listado(malos))
    elif sets:
        inf.ok("ficha.md: %d sets, %d ROMs con CRC-32 y SHA-1 bien formados" % (len(sets), sum(len(r) for _, r in sets.values())))

    # lo pendiente
    pendientes = [c for c, _ in comun.CAMPOS if PENDIENTE in campos.get(c, "")]
    vencidos = [c for c, due in comun.CAMPOS if c in pendientes and (estricto or due <= cerrada)]
    for c in vencidos:
        due = dict(comun.CAMPOS)[c]
        if due <= cerrada:
            motivo = "la compuerta %s ya está cerrada" % GATES[due].split()[0]
        else:
            motivo = "modo estricto"
        inf.error("ficha.md: «%s» todavía tiene %s (%s)" % (c, PENDIENTE, motivo))
    futuros = [c for c in pendientes if c not in vencidos]
    if futuros:
        inf.aviso("ficha.md: pendiente de completar: %s" % ", ".join(futuros))
    if not pendientes:
        inf.ok("ficha.md: sin campos pendientes")

    # procedencia: filas con las cuatro celdas
    filas = [l for l in campos["Procedencia"].splitlines() if l.startswith("|")]
    datos = [l for l in filas[2:] if l.strip()]
    if len(datos) < 1:
        inf.error("ficha.md: «Procedencia» no tiene ninguna fila de componentes")
    for l in datos:
        celdas = [c.strip() for c in l.strip().strip("|").split("|")]
        if len(celdas) != 4 or not all(celdas):
            inf.error("ficha.md: fila de «Procedencia» incompleta: %s" % l.strip())

    # regiones del oráculo
    cuerpo = campos["Regiones del oráculo"]
    regiones = comun.regiones_de_ficha(cuerpo)
    if PENDIENTE not in cuerpo:
        if not regiones:
            inf.error("ficha.md: «Regiones del oráculo» no tiene ninguna región (`- nombre fuente dirección tamaño`)")
        elif not any(r[0].endswith("_sin_pila") for r in regiones) and not any(
            l.startswith("Sin pila:") for l in cuerpo.splitlines()
        ):
            inf.error("ficha.md: falta una región `*_sin_pila` (un tramo por cada lado si la pila queda en medio de la RAM) "
                      "o una línea «Sin pila: no aplica porque …»")
    return campos, sets, regiones


# -- archivos de la carpeta -----------------------------------------------------------------------------------------
def comprobar_archivos(carpeta, nombres_rom, inf):
    prohibidos = []
    lf_mal = []
    crlf_mal = []
    revisados = 0
    for raiz, dirs, archivos in os.walk(carpeta):
        dirs[:] = [d for d in dirs if d not in CARPETAS_IGNORADAS]
        for d in dirs:
            if d.lower() in CARPETAS_PROHIBIDAS:
                prohibidos.append(os.path.join(raiz, d) + os.sep)
        for a in archivos:
            ruta = os.path.join(raiz, a)
            ext = os.path.splitext(a)[1].lower()
            if ext in EXTENSIONES_PROHIBIDAS or a in nombres_rom:
                prohibidos.append(ruta)
                continue
            try:
                with open(ruta, "rb") as f:
                    datos = f.read(8 * 1024 * 1024)
            except OSError:
                continue
            if b"\0" in datos:
                continue
            revisados += 1
            if ext in EXTENSIONES_CRLF:
                if b"\n" in datos.replace(b"\r\n", b""):
                    crlf_mal.append(ruta)
            elif b"\r" in datos:
                lf_mal.append(ruta)
    if prohibidos:
        inf.error("hay archivos de juego, código generado o arte en la carpeta (no se versionan): %s" % _listado(prohibidos))
    if lf_mal:
        inf.error("finales de línea CRLF donde deben ser LF: %s" % _listado(lf_mal))
    if crlf_mal:
        inf.error("finales de línea LF donde .bat, .cmd y .ps1 deben ser CRLF: %s" % _listado(crlf_mal))
    if not (prohibidos or lf_mal or crlf_mal):
        inf.ok("carpeta: sin archivos prohibidos y con los finales de línea correctos (%d archivos de texto)" % revisados)


# -- el código del juego --------------------------------------------------------------------------------------------------
def _textos(carpeta):
    """{ruta con «/» dentro de la carpeta: su texto} de lo que se escribe a mano."""
    res = {}
    for raiz, dirs, archivos in os.walk(carpeta):
        dirs[:] = [d for d in dirs if d not in CARPETAS_IGNORADAS]
        for a in archivos:
            if os.path.splitext(a)[1].lower() in (".c", ".h", ".cpp", ".py", ".lua", ".txt", ".cmake", ".md"):
                ruta = os.path.join(raiz, a)
                res[os.path.relpath(ruta, carpeta).replace(os.sep, "/")] = _leer(ruta)
    return res


def comprobar_huecos(textos, estado, estricto, inf):
    """Los «POR COMPLETAR (Gn)» del esqueleto: ninguno de una compuerta cerrada."""
    faltan = {}
    for ruta, texto in sorted(textos.items()):
        for n, linea in enumerate(texto.splitlines(), 1):
            for g in re.findall(re.escape(PENDIENTE) + r" \(G([0-7])\)", linea):
                faltan.setdefault(int(g), []).append("%s:%d" % (ruta, n))
    for g, donde in sorted(faltan.items()):
        if estado.get(g) in CERRADOS:
            inf.error("G%d está cerrada y queda por completar: %s" % (g, _listado(donde)))
        elif estricto:
            inf.error("queda por completar de G%d (modo estricto): %s" % (g, _listado(donde)))
        else:
            inf.aviso("por completar en G%d: %s" % (g, _listado(donde)))


def comprobar_estructura(carpeta, textos, estado, inf):
    """Que el juego se apoya en lo común (docs/ESTANDAR.md) en vez de repetirlo."""
    errores_antes = len(inf.errores)
    cerrada = lambda g: estado.get(g) in CERRADOS
    cmake = textos.get("CMakeLists.txt", "")
    placa = re.search(r"/placas/([\w-]+)/[\w-]+\.cmake\"", cmake)
    if cerrada(1):
        for falta in [f for f in ("CMakeLists.txt", "README.md") if f not in textos]:
            inf.error("G1 está cerrada y falta %s" % falta)
        if not any(re.match(r"tests/test_\w+\.py$", r) for r in textos):
            inf.error("G1 está cerrada y no hay ninguna prueba en tests/")
        if cmake and not placa:
            inf.error("CMakeLists.txt no usa el chasis ni una placa común (placas/)")
    if cerrada(2) and placa:
        volcado = textos.get("mame/volcado_cuadros.lua")
        # El de una placa que comparten varios juegos está en ella: el del juego falta o solo lo llama
        if placa.group(1) != "comun" and (volcado is None or "placas/%s/mame/volcado_cuadros.lua" % placa.group(1) in volcado):
            de_placa = os.path.join(RAIZ, "placas", placa.group(1), "mame", "volcado_cuadros.lua")
            volcado = _leer(de_placa) if os.path.isfile(de_placa) else None
        if volcado is None or "comun/mame/volcado_cuadros.lua" not in volcado:
            inf.error("G2 está cerrada y no hay un mame/volcado_cuadros.lua sobre el de placas/comun")
    if cerrada(7) and "driver.c" not in textos:
        inf.error("G7 está cerrada y falta driver.c, el contrato con la ventana común")
    de_la_placa = {r: t for r, t in textos.items() if r.startswith("src/") or r == "driver.c"}
    ventana = [r for r, t in de_la_placa.items() if re.search(r"^\s*#\s*include\s*[<\"]SDL", t, re.MULTILINE)]
    if ventana:
        inf.error("la placa y el driver no abren ventanas; usan SDL: %s" % _listado(ventana))
    nucleos = {os.path.basename(r): os.path.basename(os.path.dirname(r)) for r in glob.glob(os.path.join(RAIZ, "nucleos", "*", "*.[ch]"))}
    copias = ["%s (nucleos/%s)" % (r, nucleos[os.path.basename(r)]) for r in de_la_placa if os.path.basename(r) in nucleos]
    if copias:
        inf.error("copia archivos de nucleos/ en vez de usarlos: %s" % _listado(copias))
    if cmake and len(inf.errores) == errores_antes:
        inf.ok("código: usa lo común de placas/ y nucleos/")


def comprobar_generados(carpeta, id_, inf):
    """La tabla de sets y juego.json, si es un juego de este repo."""
    if os.path.normcase(os.path.realpath(carpeta)) != os.path.normcase(os.path.realpath(os.path.join(RAIZ, "juegos", id_))):
        return
    placa = sets_desde_ficha.placas().get(id_)
    if not placa:
        return
    try:
        textos = {sets_desde_ficha.ruta_de(id_, placa): sets_desde_ficha.generar(id_, placa),
                  os.path.join(carpeta, "juego.json"): sets_desde_ficha.generar_json(id_, placa)}
    except SystemExit as e:
        inf.error("no se puede generar la tabla de sets: %s" % e)
        return
    viejos = [os.path.basename(r) for r, t in textos.items() if not os.path.isfile(r) or _leer(r) != t]
    if viejos:
        inf.error("%s no está al día con la ficha: python placas/comun/tools/sets_desde_ficha.py %s" % (" ni ".join(viejos), id_))
    else:
        inf.ok("tabla de sets y juego.json: al día con la ficha")


# -- ROMs en disco ----------------------------------------------------------------------------------------------------
def comprobar_roms(carpeta_roms, sets, permitir_faltantes, inf):
    if not os.path.isdir(carpeta_roms):
        inf.error("--roms: no existe la carpeta %s" % carpeta_roms)
        return
    padre = next((n for n, (p, _) in sets.items() if p is None), None)
    comprobadas = 0
    faltan = []
    distintas = []
    for nombre_set, (_, roms) in sets.items():
        for r in roms:
            if r.estado == "nodump":
                continue
            zips = [nombre_set, padre or nombre_set, *sets, *comun.zips_de_dispositivo(r.nombre)]
            datos = comun.leer_rom_en_zips(carpeta_roms, zips, r.tam, r.crc)
            for candidato in [r.nombre] + ([r.merge] if r.merge else []) + comun.otros_nombres_de_dispositivo(r.nombre):
                if datos is not None:
                    break
                ruta = comun.buscar_rom(carpeta_roms, nombre_set, padre, candidato)
                if ruta:
                    with open(ruta, "rb") as f:
                        datos = f.read()
                    break
                datos = comun.leer_rom_zip(carpeta_roms, nombre_set, padre, candidato)
                if datos is not None:
                    break
            if datos is None:
                faltan.append("%s/%s" % (nombre_set, r.nombre))
                continue
            comprobadas += 1
            crc = "%08x" % (zlib.crc32(datos) & 0xFFFFFFFF)
            sha1 = hashlib.sha1(datos).hexdigest()
            if len(datos) != r.tam or crc != r.crc or sha1 != r.sha1:
                distintas.append("%s/%s (tiene %d bytes, crc %s)" % (nombre_set, r.nombre, len(datos), crc))
    if distintas:
        inf.error("ROMs que no coinciden con la ficha: %s" % _listado(distintas))
    if faltan:
        texto = "ROMs que no están en %s: %s" % (carpeta_roms, _listado(faltan))
        (inf.aviso if permitir_faltantes else inf.error)(texto)
    if not distintas and not faltan:
        inf.ok("ROMs: %d archivos coinciden en tamaño, CRC-32 y SHA-1" % comprobadas)


# -- contra MAME ---------------------------------------------------------------------------------------------------------
def comprobar_contra_mame(campos, sets, args, inf):
    if args.xml:
        with open(args.xml, encoding="utf-8", errors="replace") as f:
            _, maquinas = comun.leer_xml(f.read())
    else:
        mame = comun.encontrar_mame(args.mame)
        _, maquinas = comun.leer_xml(comun.mame_listxml(mame, list(sets)))
    por_nombre = {m.nombre: m for m in maquinas}
    tabla, _ = comun.tabla_de_sets(campos["Sets"])
    diferencias = []
    try:
        interruptores = comun.dips.de_ficha(campos.get("Almacenamiento", ""))
        if interruptores is None:
            diferencias.append("no trae los interruptores DIP (los escribe tools/alta/dips.py)")
    except comun.dips.ErrorDips as e:
        interruptores = None
        diferencias.append(str(e))
    for nombre, (_, roms) in sets.items():
        m = por_nombre.get(nombre)
        if m is None:
            diferencias.append("%s: MAME no lo conoce" % nombre)
            continue
        if nombre in tabla and tabla[nombre] != comun.fila_de_set(m):
            diferencias.append("%s: difiere su fila en la tabla de sets" % nombre)
        if interruptores is not None and interruptores.get(nombre, []) != m.dips:
            diferencias.append("%s: difieren sus interruptores DIP" % nombre)
        ficha = [(r.nombre, r.tam, r.crc, r.sha1, r.region, r.offset, r.estado, r.merge) for r in roms]
        mame_ = [(r.nombre, r.tam, r.crc, r.sha1, r.region, r.offset, r.estado, r.merge) for r in m.roms]
        if ficha != mame_:
            sobran = [x[0] for x in ficha if x not in mame_]
            faltan = [x[0] for x in mame_ if x not in ficha]
            diferencias.append("%s: difiere en %s" % (nombre, ", ".join(sorted(set(sobran + faltan))) or "el orden"))
    if diferencias:
        inf.error("la ficha no coincide con MAME: %s" % _listado(diferencias))
    else:
        inf.ok("la ficha coincide con MAME en los %d sets" % len(sets))


# -- volcados del oráculo ---------------------------------------------------------------------------------------------
def comprobar_volcado(ruta, id_carpeta, sets, regiones, inf):
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "oraculo"))
    try:
        import oraculo
    except ImportError:
        inf.error("no encuentro tools/oraculo/oraculo.py para leer %s" % ruta)
        return
    try:
        v = oraculo.Volcado.leer(ruta)
    except (oraculo.ErrorFormato, OSError) as e:
        inf.error("volcado no válido: %s" % e)
        return
    if v.juego != id_carpeta:
        inf.error("%s: el volcado es del juego «%s» y la ficha es de «%s»" % (ruta, v.juego, id_carpeta))
    if v.set not in sets:
        inf.error("%s: el set «%s» del volcado no está en la ficha" % (ruta, v.set))
    del_volcado = {(r.nombre, r.fuente, r.dir, r.tam) for r in v.regiones}
    de_ficha = set(regiones)
    if not de_ficha:
        inf.aviso("%s: la ficha todavía no declara regiones; no se pueden comparar" % ruta)
    elif del_volcado != de_ficha:
        faltan = sorted(r[0] for r in de_ficha - del_volcado)
        sobran = sorted(r[0] for r in del_volcado - de_ficha)
        inf.error("%s: las regiones del volcado no son las de la ficha (faltan en el volcado: %s; sobran: %s)"
                  % (ruta, ", ".join(faltan) or "-", ", ".join(sobran) or "-"))
    elif v.juego == id_carpeta and v.set in sets:
        inf.ok("%s: volcado válido y con las regiones de la ficha" % os.path.basename(ruta))
    if v.fin is None:
        inf.error("%s: el volcado no tiene pie «# fin»" % ruta)


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Comprueba que la carpeta de un juego cumple docs/ALTA-JUEGO.md.")
    ap.add_argument("carpeta", help="la carpeta del juego, por ejemplo juegos/ssriders")
    ap.add_argument("--roms", help="carpeta con las ROMs (cada set en su subcarpeta, plana o en .zip)")
    ap.add_argument("--permitir-faltantes", action="store_true", help="con --roms, las ROMs que faltan son aviso y no error")
    ap.add_argument("--mame", help="ruta de MAME para comprobar la ficha contra `mame -listxml`")
    ap.add_argument("--xml", help="archivo guardado de `mame -listxml` para comprobar la ficha")
    ap.add_argument("--volcado", action="append", default=[], help="volcado del oráculo a comparar con la ficha (repetible)")
    ap.add_argument("--estricto", action="store_true", help="cualquier POR COMPLETAR es un error, sin importar las compuertas")
    args = ap.parse_args(argv)

    carpeta = os.path.abspath(args.carpeta)
    id_carpeta = os.path.basename(carpeta.rstrip("/\\"))
    inf = Informe()
    if not os.path.isdir(carpeta):
        print("error: no existe la carpeta %s" % args.carpeta, file=sys.stderr)
        return 2
    ruta_ficha, ruta_estado = os.path.join(carpeta, "ficha.md"), os.path.join(carpeta, "ESTADO.md")
    for r in (ruta_ficha, ruta_estado):
        if not os.path.isfile(r):
            inf.error("falta %s" % os.path.relpath(r, carpeta))
    cerrada, estado = -1, {}
    if os.path.isfile(ruta_estado):
        cerrada = comprobar_estado(_leer(ruta_estado), inf, datetime.date.today())
        filas = comun.parsear_estado(_leer(ruta_estado))[0]
        estado = {GATES.index(f["compuerta"]): f["estado"] for f in filas if f["compuerta"] in GATES}
    resultado = None
    if os.path.isfile(ruta_ficha):
        resultado = comprobar_ficha(_leer(ruta_ficha), id_carpeta, cerrada, args.estricto, inf)
    nombres_rom = set()
    if resultado:
        _, sets, regiones = resultado
        nombres_rom = {r.nombre for _, roms in sets.values() for r in roms}
    if cerrada >= 1 and not os.path.isfile(os.path.join(carpeta, "juego.json")):
        inf.error("G1 está cerrada y falta juego.json: lo escribe placas/comun/tools/sets_desde_ficha.py %s" % id_carpeta)
    comprobar_archivos(carpeta, nombres_rom, inf)
    textos = _textos(carpeta)
    comprobar_huecos({r: t for r, t in textos.items() if r not in ("ficha.md", "ESTADO.md")}, estado, args.estricto, inf)
    comprobar_estructura(carpeta, textos, estado, inf)
    if resultado:
        comprobar_generados(carpeta, id_carpeta, inf)
    try:
        if resultado:
            if args.roms:
                comprobar_roms(args.roms, resultado[1], args.permitir_faltantes, inf)
            if args.mame or args.xml:
                comprobar_contra_mame(resultado[0], resultado[1], args, inf)
            for v in args.volcado:
                comprobar_volcado(v, id_carpeta, resultado[1], resultado[2], inf)
        elif args.roms or args.mame or args.xml or args.volcado:
            inf.aviso("no se hicieron las comprobaciones opcionales porque la ficha no se pudo leer")
    except ErrorHerramienta as e:
        inf.error(str(e))
    if cerrada >= 2 and not args.volcado:
        inf.aviso("G2 está cerrada y no se comprobó ningún volcado (usa --volcado ARCHIVO)")
    inf.imprimir()
    return 1 if inf.errores else 0


if __name__ == "__main__":
    sys.exit(main())
