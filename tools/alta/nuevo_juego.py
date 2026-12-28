#!/usr/bin/env python3
"""Empieza el alta de un juego (G0): mira qué placa le toca y crea juegos/<id>/ con su ficha, su ESTADO.md y su esqueleto.

    python tools/alta/nuevo_juego.py SET --informe                 no escribe nada: qué placa, qué chips faltan y qué no cabe
    python tools/alta/nuevo_juego.py SET --clones todos            crea la carpeta
    python tools/alta/nuevo_juego.py SET --placa cps1|propia|ninguna       elige tú el camino

MAME se busca en --mame, en MAME_EXE o en el PATH; con --xml se usa un `mame -listxml` guardado.

El camino sale de la CPU principal y del driver de MAME, comparado con el de las fichas del repo:

  placa existente    una de placas/ que ya usan juegos de ese driver, con la CPU que sea: el juego pone su tabla de sets y lo que sea suyo
  placa de un juego  la tiene un juego en su carpeta: antes de copiarla se lleva a placas/ (docs/MUDAR-JUEGO.md). Solo escribe la ficha
  placa propia       un 68000 o un Z80 de un driver que el repo no tiene: el esqueleto compila y corre desde el primer día, sobre el chasis
  sin esqueleto      otra CPU: solo escribe la ficha. Con una CPU Konami, el modelo es juegos/simpsons; con un 6809, juegos/ddragon

El esqueleto sale de placas/<placa>/plantilla. El de una placa propia, de placas/comun/plantilla y de lo que cambia con su CPU
(plantilla_68000 o plantilla_z80). Lo que falta lleva `POR COMPLETAR (Gn)`, con la compuerta que lo pide: validar_juego.py lo exige al
cerrarla. Nunca pisa un archivo que ya existe.
Solo biblioteca estándar; Python 3.8 o posterior. Flujo completo: docs/ALTA-JUEGO.md.
"""
import argparse
import glob
import os
import re
import sys
from fractions import Fraction

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comun  # noqa: E402
import ficha_desde_mame  # noqa: E402
from comun import ErrorHerramienta  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tools"))
import sets_desde_ficha  # noqa: E402

# Dispositivos de MAME que no piden un núcleo: son de la ventana, del chasis o de unas líneas en la placa
SIN_NUCLEO = re.compile(r"^(screen|palette|speaker|gfxdecode|watchdog|timer|nvram|generic_latch_\d+|buffered_spriteram\d+|"
                        r"input_merger_\w+|ls\d+|ticket_dispenser)$")
# Los que en nucleos/ se llaman de otra forma
NUCLEO = {"m68000": "m68k", "k053246": "k053247", "mc6809": "m6809", "mc6809e": "m6809", "hd6309e": "m6809", "hd63701y0": "hd6301",
          "93c46_8": "er5911"}
CPU_68000, CPU_Z80 = "Motorola MC68000", "Zilog Z80"
# Las que el chasis corre pero no tienen esqueleto: cómo se llaman, y el juego que sirve de modelo. El 6309, solo si no sale del modo emulación
SIN_ESQUELETO = {"KONAMI CPU": ("una CPU Konami", "simpsons"), "Motorola MC6809": ("un 6809", "ddragon"),
                 "Motorola MC6809E": ("un 6809", "ddragon"), "Hitachi HD6309E": ("un HD6309, que en modo emulación es un 6809", "ddragon")}
# Las que corre el chasis (placas/comun/src/cpu.h), y los huecos de placas/comun/plantilla que dependen de la CPU
CHASIS = {
    CPU_68000: {
        "CPU": "68000",
        "NUCLEOS": "bus m68k m68k_irq m68k_placa",
        "APARTE": ("jb", "trace", "plan.fijo", "al_leer_vector"),
        "MEDIR_IRQ": "al_leer_vector",
        "IRQ_MEDIR": "niveles = { 4 },              -- POR COMPLETAR (G2): los de src/mijuego_maquina.c",
        "IRQ_VOLCADO": "irq = 4,                      -- POR COMPLETAR (G2): MIJUEGO_IRQ_CUADRO y las regiones de src/mijuego_oraculo.c",
        "PROGRAMA_PY": "desde=0x400, irqs={4: None}, ",
        "ORACULO_FORMA": """    const u8 *v = &g->rom[(24 + MIJUEGO_IRQ_CUADRO) * 4];
    OraculoForma f = {
        .juego = "mijuego", .set = set, .nivel = MIJUEGO_IRQ_CUADRO,
        .vector = (u32)v[0] << 24 | (u32)v[1] << 16 | (u32)v[2] << 8 | v[3],""",
    },
    CPU_Z80: {
        "CPU": "Z80",
        "NUCLEOS": "bus_z80 z80 z80_placa",
        "APARTE": ("trace", "plan.fijo"),
        "MEDIR_IRQ": "plan.fijo.al_atender",
        "IRQ_MEDIR": "rutina = 0x38,                -- POR COMPLETAR (G2): en IM 2, vector = la dirección de su entrada de la tabla",
        "IRQ_VOLCADO": "rutina = 0x38,                -- POR COMPLETAR (G2): la misma que en medir_tiempos.lua, y las regiones de "
                       "src/mijuego_oraculo.c",
        "PROGRAMA_PY": "",
        "ORACULO_FORMA": """    /* POR COMPLETAR (G2): en IM 2, la rutina de la IRQ del cuadro; si cambia de un set a otro, .sin_vector = 1 */
    OraculoForma f = {
        .juego = "mijuego", .set = set, .de_16_bits = 1, .nivel = MIJUEGO_IRQ_CUADRO, .vector = 0x38,""",
    },
}
# Lo que admite el contrato de la ventana (frontal/arcade_juego.h) y la tabla de la máquina (placas/comun/src/arcade_maquina.h)
JUGADORES, BOTONES, CHIPS = 4, 6, 6
CONTROLES = {"joy", "only_buttons"}


# -- Lo que ya hay en el repo -----------------------------------------------------------------------------------------
class DelRepo:
    """Un juego que ya está: su driver de MAME, sus chips y la placa compartida que usa, si la usa."""

    def __init__(self, id_, placa):
        with open(os.path.join(RAIZ, "juegos", id_, "ficha.md"), encoding="utf-8") as f:
            _, campos, _, _ = comun.parsear_ficha(f.read())
        self.id, self.placa = id_, placa
        driver = re.search(r"^Driver en MAME: `([^`]+)`", campos.get("Sets", ""), re.MULTILINE)
        self.driver = driver.group(1) if driver else ""
        chips = campos.get("CPU principal", "") + campos.get("CPU de sonido y chips", "")
        lista = re.search(r"^- Dispositivos según MAME: (.+)$", chips, re.MULTILINE)
        self.dispositivos = set(re.findall(r"`([a-z]\w+)`", lista.group(1))) if lista else set()
        modelo = re.search(r"^- Modelo según MAME: (.+) \(`", chips, re.MULTILINE)
        self.cpu = modelo.group(1) if modelo else ""


def juegos_del_repo():
    de_placa = {}
    for ruta in glob.glob(os.path.join(RAIZ, "placas", "*", "")):
        nombre = os.path.basename(os.path.dirname(ruta))
        if nombre != "comun":
            de_placa.update({j: nombre for j in sets_desde_ficha.juegos_de(nombre)})
    fichas = glob.glob(os.path.join(RAIZ, "juegos", "*", "ficha.md"))
    return [DelRepo(i, de_placa.get(i)) for i in sorted(os.path.basename(os.path.dirname(f)) for f in fichas)]


def nucleo_de(dispositivo):
    """El nombre en nucleos/ de un dispositivo de MAME, o None."""
    for nombre in (NUCLEO.get(dispositivo, dispositivo), re.sub(r"_[a-z0-9]+$", "", dispositivo)):
        if os.path.isdir(os.path.join(RAIZ, "nucleos", nombre)):
            return nombre
    return None


# -- El informe de G0 -----------------------------------------------------------------------------------------------------
class Informe:
    """Qué camino le toca al juego, qué chips tiene y qué no cabe todavía en el repo."""

    def __init__(self, maquinas, pedida=None):
        self.p = maquinas[0]
        self.cpu = comun.cpu_principal(self.p)
        repo = [j for j in juegos_del_repo() if j.id != self.p.nombre]
        self.parientes = [j for j in repo if j.driver == self.p.driver]
        compartida = next((j.placa for j in self.parientes if j.placa), None)
        if pedida:
            self.camino, self.placa = pedida, None if pedida in ("propia", "ninguna") else pedida
            self.parientes = [j for j in repo if j.placa == pedida] if self.placa else []
        elif compartida:                # antes que la CPU: si la placa ya está, da igual que no haya esqueleto para ella
            self.camino, self.placa = compartida, compartida
        elif not self.cpu or self.cpu.nombre not in CHASIS:
            self.camino, self.placa = "ninguna", None
        else:
            self.camino, self.placa = "de otro juego" if self.parientes else "propia", None
        if self.placa and not self.parientes:
            raise ErrorHerramienta("no hay ninguna placa %s con juegos en placas/" % self.placa)
        self.chips = [(d, nucleo_de(d), [j.id for j in repo if d in j.dispositivos])
                      for d in sorted(set(self.p.devices)) if not SIN_NUCLEO.match(d)]
        de_la_placa = set().union(*(j.dispositivos for j in self.parientes))
        self.nuevos = [d for d, _, _ in self.chips if d not in de_la_placa and d != "m68000"] if self.parientes else []
        self.avisos = list(self.lo_que_no_cabe(maquinas))

    def lo_que_no_cabe(self, maquinas):
        p = self.p
        if self.cpu and self.cpu.nombre in SIN_ESQUELETO:
            if not self.placa:
                yield "la CPU principal es %s: el chasis la admite, pero no hay esqueleto. El modelo es juegos/%s" % SIN_ESQUELETO[self.cpu.nombre]
        elif self.cpu and self.cpu.nombre not in CHASIS:
            yield ("la CPU principal es %s: el chasis (planificador, estado, run, oráculo y recompilador) es para el 68000, el Z80, la "
                   "CPU Konami y el 6809" % self.cpu.nombre)
        for nombre in CHASIS:
            n = sum(1 for c in p.chips if c.nombre == nombre)
            if n > 1:           # el núcleo de cada CPU se compila para una sola estructura
                yield "tiene %d %s y el chasis lleva uno: los demás son el núcleo compilado otra vez (placas/comun/README.md, «Dos CPU iguales»)" % (
                    n, nombre.replace("Motorola ", "").replace("Zilog ", ""))
        if self.cpu and self.cpu.nombre == CPU_Z80 and any(r.region == "maincpu" and int(r.offset or "0", 16) >= 0x10000 for r in p.roms):
            yield "su programa pasa de los 64 KB que ve el Z80: lleva bancos, y nucleos/bus_z80 y nucleos/z80_gen todavía no los tienen"
        for d in p.displays:
            if d.tipo != "raster":
                yield "la pantalla es %s y la ventana solo dibuja imágenes" % d.tipo
        if len(p.displays) != 1:
            yield "tiene %d pantallas y la ventana muestra una" % len(p.displays)
        if p.input:
            raros = sorted({c[0] for c in p.input.controles} - CONTROLES)
            if raros:
                yield "se maneja con %s y la ventana solo da palanca y botones" % ", ".join(raros)
        for m in maquinas:
            f = comun.fila_de_set(m)
            if f.jugadores.isdigit() and int(f.jugadores) > JUGADORES:
                yield "%s es de %s jugadores y la ventana admite %d" % (m.nombre, f.jugadores, JUGADORES)
            if f.botones.isdigit() and int(f.botones) > BOTONES:
                yield "%s tiene %s botones por jugador y la ventana admite %d" % (m.nombre, f.botones, BOTONES)
            if m.discos:
                yield "%s usa un disco (CHD) y el cargador solo lee ROM" % m.nombre
            sin_volcar = sum(1 for r in m.roms if r.estado == "nodump")
            if sin_volcar:
                yield "a %s le faltan %d ROM que MAME no tiene volcadas" % (m.nombre, sin_volcar)
        if len(comun.otros_chips(p)) + 1 > CHIPS:
            yield "tiene %d CPU y chips de sonido y en la tabla de la máquina caben %d (ARCADE_CHIPS)" % (
                len(comun.otros_chips(p)) + 1, CHIPS)
        if p.estado_driver != "good":
            yield "MAME da el driver por «%s»: puede no servir de referencia" % p.estado_driver

    def con_esqueleto(self):
        """Las carpetas de la plantilla; ninguna si este camino no tiene."""
        if self.camino == "propia" and self.cpu and self.cpu.nombre in CHASIS:
            return [os.path.join(RAIZ, "placas", "comun", c) for c in ("plantilla", "plantilla_" + CHASIS[self.cpu.nombre]["CPU"].lower())]
        carpeta = os.path.join(RAIZ, "placas", self.placa, "plantilla") if self.placa else ""
        return [carpeta] if os.path.isdir(carpeta) else []

    def id_en_c(self):
        """¿El id acaba en nombres de C? Sin plantilla no se sabe, y se dice que sí. En CPS1 no: sus tablas se llaman igual en cada juego."""
        plantillas = self.con_esqueleto()
        for ruta in (r for p in plantillas for r in glob.glob(os.path.join(p, "**", "*.[ch]"), recursive=True)):
            with open(ruta, encoding="utf-8") as f:
                if "mijuego" in f.read().lower():
                    return True
        return not plantillas

    def texto(self):
        p, ids = self.p, ", ".join(j.id for j in self.parientes)
        out = ["%s: %s (%s, %s), %s en MAME" % (p.nombre, p.descripcion, p.fabricante, p.anio, p.driver), ""]
        if self.placa:
            out.append("CAMINO: placa existente, placas/%s (la usan %s)." % (self.placa, ids))
            if self.nuevos:
                out.append("  Chips que esos juegos no tienen: %s. Si son de la placa, se le agregan a ella." % ", ".join(self.nuevos))
            if not self.con_esqueleto():
                out.append("  Esa placa no tiene plantilla: el modelo es la carpeta de %s." % self.parientes[-1].id)
        elif self.camino == "de otro juego":
            out.append("CAMINO: la placa la tiene %s en su carpeta. Antes de escribir otra se lleva a placas/ (docs/MUDAR-JUEGO.md)." % ids)
            if self.nuevos:
                out.append("  Chips que ese juego no tiene: %s." % ", ".join(self.nuevos))
            out.append("  Si al mirarla resulta ser otra placa que solo comparte archivo en MAME: --placa propia.")
        elif self.camino == "propia":
            out.append("CAMINO: placa propia, un %s" % (
                "Z80 sobre el chasis. El modelo es juegos/pengo." if self.cpu and self.cpu.nombre == CPU_Z80 else
                "68000 sobre el chasis. El modelo es juegos/snowbros; juegos/xmen, si trae chips de Konami."))
        else:
            out.append("CAMINO: sin esqueleto. Se escribe la ficha. %s" % (
                "La placa se escribe entera sobre el chasis; el modelo es juegos/%s." % SIN_ESQUELETO[self.cpu.nombre][1]
                if self.cpu and self.cpu.nombre in SIN_ESQUELETO else
                "Antes de seguir hay que decidir cómo se corre su CPU."))
        out += ["", "CHIPS"]
        for d, nucleo, quien in self.chips:
            if nucleo:
                que = "nucleos/%s" % nucleo
            elif quien:
                que = "no está en nucleos/; lo tiene la placa de %s" % ", ".join(quien)
            else:
                que = "FALTA: busca antes un núcleo con licencia MIT"
            out.append("  %-22s %s" % (d, que))
        if self.avisos:
            out += ["", "NO CABE TODAVÍA, O HAY QUE MIRARLO"] + ["  - %s" % a for a in self.avisos]
        return "\n".join(out)


# -- El esqueleto ------------------------------------------------------------------------------------------------------------
# De cada modo de roms.h, cuántos bytes de la región hay hasta el siguiente trozo del mismo archivo y cuántas veces lo que mide el
# archivo ocupa el tramo donde entra
MODOS = {"ROM_LINEAL": (1, 1), "ROM_BYTE": (2, 2), "ROM_PALABRA32": (4, 2), "ROM_PALABRA64": (8, 4), "ROM_BYTE64": (8, 8)}


def modo_de(roms):
    """El modo de roms.h de los archivos de una región, según sus desplazamientos; None si no hay uno para todos."""
    despl = {(int(r.offset or "0", 16), r.tam) for r in roms}

    def tienen(pasos):
        return all(all((o ^ paso, t) in despl for paso in pasos) for o, t in despl)
    if tienen((1, 2, 4)):
        return "ROM_BYTE64"
    if tienen((2, 4)):
        return "ROM_PALABRA64"
    if tienen((1, 2)):
        return None                     # ROM_LOAD32_BYTE: roms.h no lo tiene
    if tienen((1,)):
        return "ROM_BYTE"
    if tienen((2,)):
        return "ROM_PALABRA32"
    if any((o ^ paso, t) in despl for o, t in despl for paso in (1, 2)):
        return None                     # unos sí y otros no
    tramos = sorted((int(r.offset or "0", 16), r.tam) for r in roms)
    if any(a + tam > b for (a, tam), (b, _) in zip(tramos, tramos[1:])):
        return None                     # se enciman: un archivo entra en dos mitades (ROM_CONTINUE) o en medios bytes
    return "ROM_LINEAL"


class Region:
    """Una región de ROM de la ficha: su campo en la estructura, su constante, su tamaño y su modo de carga."""

    def __init__(self, nombre, maquinas):
        self.nombre, self.principal = nombre, nombre == "maincpu"
        limpio = re.sub(r"\W", "_", nombre)
        self.campo, self.constante = ("rom", "ROM") if self.principal else ("rom_" + limpio, limpio.upper())
        modos, self.tam = set(), 0
        for m in maquinas:
            roms = [r for r in m.roms if r.region == nombre and r.estado != "nodump"]
            if roms:
                modo = modo_de(roms)
                modos.add(modo)
                paso, veces = MODOS[modo or "ROM_LINEAL"]
                self.tam = max([self.tam] + [int(r.offset or "0", 16) // paso * paso + r.tam * veces for r in roms])
        self.tam += self.tam % 2
        self.modo = modos.pop() if len(modos) == 1 else None

    def tam_c(self):
        return "MIJUEGO_ROM_TAM" if self.principal else "MIJUEGO_%s_TAM" % self.constante

    def enum_c(self):
        return "MIJUEGO_REG_%s" % ("PROG" if self.principal else self.constante)


def regiones_de(maquinas):
    """Las regiones con archivos, la del programa primero. Las lógicas programables no las lee nadie."""
    nombres = []
    for m in maquinas:
        for r in m.roms:
            if r.region and r.region not in nombres and r.estado != "nodump" and not r.region.endswith("plds"):
                nombres.append(r.region)
    if "maincpu" not in nombres:
        raise ErrorHerramienta("%s no tiene ROM en la región maincpu" % maquinas[0].nombre)
    nombres.sort(key=lambda n: n != "maincpu")
    return [Region(n, maquinas) for n in nombres]


def mapa_z80(maquinas):
    """(los tramos de ROM que ve el Z80, tres páginas de 4 KB libres para la RAM, el perro guardián y los puertos): lo que se sabe antes
    de medir. Un programa que no deja huecos se recorta a sus primeros 32 KB: lo de después van a ser bancos."""
    con_rom = set()
    for m in maquinas:
        for r in m.roms:
            if r.region == "maincpu" and r.estado != "nodump":
                ini = int(r.offset or "0", 16)
                con_rom.update(range(ini >> 8, (ini + r.tam + 0xFF) >> 8))
    for tope in (0x100, 0x80):
        paginas = sorted(p for p in con_rom if p < tope)
        libres = [n << 12 for n in range(16) if not any(n * 16 + k in paginas for k in range(16))]
        if len(libres) >= 3:
            break
    tramos = []
    for p in paginas:
        if tramos and tramos[-1][1] == p * 0x100 - 1:
            tramos[-1][1] += 0x100
        else:
            tramos.append([p * 0x100, p * 0x100 + 0xFF])
    return tramos, libres[:3]


def filas_z80(tramos, ram, perro, puertos):
    """Las filas del mapa, en orden de dirección como las pide nucleos/bus_z80."""
    filas = [(a, "BUS_Z80_ROM(0x%04X, 0x%04X, 0x0000, %s, NULL)," % (a, b, "rom[0x%04X]" % a if a else "rom")) for a, b in tramos]
    filas += [(ram, "BUS_Z80_RAM(MIJUEGO_RAM_BASE, MIJUEGO_RAM_BASE + MIJUEGO_RAM_TAM - 1u, 0x0000, ram, NULL),"),
              (perro, "BUS_Z80_ES (0x%04X, 0x%04X, 0x0000, NULL, perro_escribir)," % (perro, perro)),
              (puertos, "BUS_Z80_ES (0x%04X, 0x%04X, 0x0000, puerto_leer, NULL)," % (puertos, puertos + 4))]
    return "\n".join("    " + f for _, f in sorted(filas))


def pantalla(p):
    """(la línea .pantalla de la máquina en C, la del vblank)"""
    d = p.displays[0]
    if d.pixclock:
        return ("    .pantalla = { .pixel_hz = %s, .pixeles = %s, .lineas = %s, .vblank = %s, .cuadro = %s },"
                % (d.pixclock, d.htotal, d.vtotal, d.vbstart, d.vbstart), d.vbstart)
    # MAME la describe por su frecuencia: 262 líneas y un vblank que empieza 16 después de la última visible, hasta medirlo
    lineas, vblank = max(262, int(d.height) + 32), int(d.height) + 16
    hz = Fraction(d.refresh).limit_denominator(10000) * lineas
    return ("    /* POR COMPLETAR (G2): las líneas de un cuadro y la del vblank, medidas en MAME, que solo da %s Hz y %sx%s */\n"
            "    .pantalla = { .pixel_hz = %d, .pixeles = %d, .lineas = %d, .vblank = %d, .cuadro = %d },"
            % (d.refresh, d.width, d.height, hz.numerator, hz.denominator, lineas, vblank, vblank), str(vblank))


def valores_comunes(maquinas):
    p = maquinas[0]
    cpu = comun.cpu_principal(p)
    clones = len(maquinas) - 1
    return {
        "TITULO": re.sub(r" \([^()]*\)$", "", p.descripcion),
        "FABRICANTE": p.fabricante,
        "ANIO": p.anio,
        "CLONES": " y %s" % ("su clon" if clones == 1 else "sus %d clones" % clones) if clones else "",
        "N_SETS": str(len(maquinas)),
        "CPU": CHASIS[cpu.nombre]["CPU"] if cpu and cpu.nombre in CHASIS else "programa",
    }


def valores_propia(maquinas, informe):
    """Los huecos de placas/comun/plantilla y de la de su CPU."""
    p, v, es_z80 = maquinas[0], valores_comunes(maquinas), informe.cpu.nombre == CPU_Z80
    regiones = regiones_de(maquinas)
    otras = [r for r in regiones if not r.principal]
    filas = [comun.fila_de_set(m) for m in maquinas]
    jugadores = min(JUGADORES, int(filas[0].jugadores) if filas[0].jugadores.isdigit() else 2)
    botones = min(4, int(filas[0].botones) if filas[0].botones.isdigit() else 2)
    chips = [c for c in [informe.cpu] + comun.otros_chips(p) if c.reloj][:CHIPS]
    # La RAM, el perro guardián y los puertos, en direcciones inventadas por encima de la ROM
    if es_z80:
        tramos, (ram, perro, puertos) = mapa_z80(maquinas)
        regiones[0].modo = "ROM_LINEAL"
        ram_tam, sin_dispositivo = 0x1000, puertos + 0x800
        programa = "{ %s }" % ", ".join("{ 0x%04X, 0x%04X }" % tuple(t) for t in tramos)
        v["MAPA"] = filas_z80(tramos, ram, perro, puertos)
    else:
        ram = (regiones[0].tam + 0xFFFFF) // 0x100000 * 0x100000
        perro, puertos = ram + 0x100000, ram + 0x200000
        ram_tam, sin_dispositivo = 0x4000, 0xFFFFFE
        programa = "{ 0x000000, 0x%06X }" % (regiones[0].tam - 1)
    linea, vblank = pantalla(p)
    audio = next((c.tag for c in p.chips if c.tipo == "cpu" and c is not informe.cpu), None)
    nucleos = sorted({n for _, n, _ in informe.chips if n and n not in (("z80",) if es_z80 else ("m68k",))})
    mal = [r.nombre for r in regiones if not r.modo]
    nota = "Los modos salen de los desplazamientos de la ficha. ROM_LOAD16_WORD_SWAP no se distingue ahí de ROM_LOAD: si la prueba contra " \
           "MAME\n(test_g1_las_rom_y_las_lecturas_son_las_de_mame) dice que una región no es la suya, es ROM_INTERCAMBIO.\n\n" \
           "POR COMPLETAR (G1): los modos, comprobados con esa prueba%s." % (
               "; y hace falta filas(), como en placas/cps1/tools/regiones.py, para\n%s: sus archivos no entran todos de un mismo modo" % ", ".join(mal) if mal else "")
    v.update(CHASIS[informe.cpu.nombre])
    v.update({
        "APARTE": "\n".join("    ESTADO_APARTE(e, g->%s);" % c for c in CHASIS[informe.cpu.nombre]["APARTE"]),
        "DRIVER": p.driver,
        "RELOJ": informe.cpu.reloj,
        "ROM_TAMS": "\n".join("#define %-24s 0x%Xu" % (r.tam_c(), r.tam) for r in regiones),
        "ROM_CAMPOS": "\n".join("    u8   %s[%s];" % (r.campo, r.tam_c()) for r in regiones),
        "PROGRAMA_LUA": programa,
        "RAM_BASE": "0x%X" % ram,
        "RAM_TAM": "0x%X" % ram_tam,
        "RAM_SIN_PILA": "0x%X" % (ram_tam - 0x200),
        "PERRO": "0x%X" % perro,
        "PUERTOS": "0x%X" % puertos,
        "CHIPS": "\n".join('        { "%s", "%s", %s },' % (c.tag, c.nombre, c.reloj) for c in chips),
        "ANCHO": p.displays[0].width,
        "ALTO": p.displays[0].height,
        "PANTALLA": linea,
        "VBLANK": vblank,
        "REGIONES_ENUM": ", ".join(r.enum_c() for r in regiones),
        "REGIONES_CARGA": "\n".join("    r[%s] = (RomRegion){ g->%s, sizeof g->%s };" % (r.enum_c(), r.campo, r.campo) for r in regiones),
        "REGIONES_RUN": "\nstatic const RunRegion REGIONES[] = {\n%s\n};\n" % "\n".join(
            '    RUN_REGION("%s", %s),' % (r.nombre, r.campo) for r in otras) if otras else "",
        "REGIONES_RUN_CAMPO": "\n    .regiones = REGIONES, .n_regiones = ROM_N(REGIONES)," if otras else "",
        "REGIONES_PY": "\n".join('    "%s": ("%s", "%s"),' % (r.nombre, r.enum_c(), r.modo or "ROM_LINEAL") for r in regiones),
        "REGIONES_LUA": ", ".join('"%s"' % r.nombre for r in otras),
        "REGIONES_NOTA": nota,
        "NUCLEOS_DESPUES": ": " + ", ".join(nucleos) if nucleos else "",
        "CPUS_LUA": 'main = ":maincpu"' + (', audio = ":%s"' % audio if audio else ""),
        "LECTURAS": "%06x" % sin_dispositivo,
        "JUGADORES": str(jugadores),
        "BOTONES": str(botones),
        "MAGIA": "0x%08Xu" % int.from_bytes((p.nombre.upper()[:3].ljust(3, "_") + "1").encode("ascii"), "little"),
    })
    return v


def valores_cps1(maquinas, informe):
    """Los de placas/cps1/plantilla."""
    v = valores_comunes(maquinas)
    gfx = next((r for r in regiones_de(maquinas) if r.nombre == "gfx"), None)
    renglones, renglon = [], ""
    for m in maquinas:
        if len(renglon) + len(m.nombre) > 100:
            renglones.append(renglon)
            renglon = ""
        renglon += m.nombre + " "
    renglones.append(renglon.rstrip())
    botones = max(int(f.botones) if f.botones.isdigit() else 3 for f in map(comun.fila_de_set, maquinas))
    v.update({
        "SETS_C": "\n              ".join('"%s"' % r for r in renglones),
        "ES": "CPS1_ES_6_BOTONES(0x00, 0x0000)" if botones > 3 else "CPS1_ES_3_BOTONES(0x00, 0x0000)",
        "GFX_TAM": "0x%X" % (gfx.tam if gfx else 0x200000),
    })
    return v


VALORES = {"propia": valores_propia, "cps1": valores_cps1, "namco-pacman": lambda maquinas, informe: valores_comunes(maquinas)}


def esqueleto(maquinas, informe):
    """{ruta dentro de juegos/<id>: texto}, o {} si el camino no tiene plantilla."""
    plantillas = informe.con_esqueleto()
    if not plantillas:
        return {}
    id_ = maquinas[0].nombre
    valores = VALORES[informe.camino](maquinas, informe)
    nombres = lambda t: t.replace("mijuego", id_).replace("Mijuego", id_.capitalize()).replace("MIJUEGO", id_.upper())
    fuentes = {os.path.relpath(r, p): r for p in plantillas for r in glob.glob(os.path.join(p, "**", "*.*"), recursive=True)
               if "__pycache__" not in r}
    fuentes.setdefault("README.md", os.path.join(RAIZ, "placas", "comun", "plantilla", "README.md"))      # es igual para todos
    res = {}
    for rel, ruta in sorted(fuentes.items()):
        with open(ruta, encoding="utf-8") as f:
            texto = f.read()
        # Un hueco que no está en `valores` es un KeyError: la plantilla y este archivo no se corresponden
        texto = nombres(re.sub(r"@([A-Z_]+)@", lambda m: valores[m.group(1)], texto))
        res[nombres(rel).replace(os.sep, "/")] = texto
    return res


SIGUE = """
SIGUE
  1. Lee la ficha y rellena lo que MAME no sabe. Con las ROM: python tools/alta/validar_juego.py juegos/{id} --roms RUTA/roms/{id} --mame RUTA
  2. Busca un núcleo o un recompilador con licencia MIT para lo que falte y anótalo en «Procedencia».
  3. Cierra G0 en juegos/{id}/ESTADO.md. Cada compuerta, en docs/ALTA-JUEGO.md."""


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Empieza el alta de un juego: su placa, su ficha y su esqueleto.")
    ficha_desde_mame.opciones_de_mame(ap)
    ap.add_argument("--placa", help="una de placas/, `propia` o `ninguna` (solo la ficha); por omisión la elige el driver de MAME")
    ap.add_argument("--informe", action="store_true", help="no escribe nada")
    args = ap.parse_args(argv)
    try:
        if not comun.RE_ID.match(args.set):
            raise ErrorHerramienta("«%s» no sirve de id: lleva minúsculas, cifras y _" % args.set)
        version, maquinas = ficha_desde_mame.leer_de_mame(args)
        informe = Informe(maquinas, args.placa)
        if args.set[0].isdigit() and informe.id_en_c():
            raise ErrorHerramienta("«%s» no sirve de id con este camino: en C, un nombre no puede empezar con una cifra" % args.set)
        print(informe.texto())
        if not informe.placa and not args.xml:
            otros = [n for n in comun.mame_del_driver(comun.encontrar_mame(args.mame), informe.p.driver) if n != args.set]
            if otros:
                print("\nEN EL MISMO DRIVER DE MAME\n  %s\n  Si alguno lleva esta placa, se escribe en placas/ desde el principio, con el nombre de la "
                      "placa, y no en la carpeta del juego." % ", ".join(otros))
        if args.informe:
            return 0
        archivos = {"ficha.md": ficha_desde_mame.generar_ficha(version, maquinas, args.set), "ESTADO.md": comun.plantilla_estado(args.set)}
        archivos.update(esqueleto(maquinas, informe))
        carpeta = os.path.join(RAIZ, "juegos", args.set)
        ya = [n for n in archivos if os.path.exists(os.path.join(carpeta, n))]
        if ya:
            raise ErrorHerramienta("juegos/%s ya tiene %s: esta herramienta es para empezar" % (args.set, ", ".join(sorted(ya)[:5])))
        for nombre, texto in archivos.items():
            ruta = os.path.join(carpeta, nombre)
            os.makedirs(os.path.dirname(ruta), exist_ok=True)
            with open(ruta, "w", encoding="utf-8", newline="\n") as f:
                f.write(texto)
        print("\nESCRITO en juegos/%s: %s" % (args.set, ", ".join(sorted(archivos))))
        if "CMakeLists.txt" in archivos:
            sets_desde_ficha.main([args.set])       # <id>_sets.c y juego.json, desde la ficha
        print(SIGUE.format(id=args.set))
    except (ErrorHerramienta, OSError) as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
