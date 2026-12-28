"""Las pruebas de cada compuerta (docs/ALTA-JUEGO.md) de un juego con placa propia, de cualquier CPU del chasis, iguales para todos.

El tests/test_<id>.py de cada juego hereda de Compuertas, pone sus datos y agrega lo que solo tiene él:

    class Pruebas(compuertas.Compuertas, unittest.TestCase):
        JUEGO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        LECTURAS = "080000,400002"

Lo demás sale de la carpeta del juego: sus sets, de juego.json; los núcleos que usa, de su CMakeLists.txt o del .cmake de la placa que
comparte con otros (arcade_placa_propia); y qué compuertas se prueban, de su ESTADO.md: las que están en `pendiente` se saltan. Hace
falta un compilador de C (clang, gcc o cc).

Sin ROM se prueban la carpeta (validar_juego.py), la tabla de sets, el uso de los programas, el código recompilado de un programa
inventado y el driver. Con variables de entorno, además:

  <ID>_ROMS      la carpeta del set padre, con cada clon en su subcarpeta: las ROM de cada set, el arranque, el código recompilado de
                 todos y una partida larga
  MAME_EXE       (con <ID>_ROMS) MAME 0.289: las regiones, el volcado del oráculo, el audio, los ciclos y las capturas de MAME contra las
                 del juego. La carpeta tiene que llamarse como el padre, o MAME_ROMPATH decirle a MAME dónde están
  MAME_GUARDADO  (con MAME_EXE) una carpeta donde queda lo que deja cada corrida de MAME, para no repetirla (mame_guardado.py)
  SOLO_PADRE     con 1, lo que recorre todos los sets corre solo con el padre. Es para trabajar en una compuerta; no la cierra
  CUADROS_PARTIDA    cuántos cuadros de cada partida de G6 se comparan con MAME, en todos los sets y sin las capturas. Es la medida larga con
                 la que se cierra G6 (30000); la batería no la pone
  SST_M68K       la carpeta con los *.json.gz de las SingleStepTests del 68000 (testroms/680x0/68000/v1 de retrorecomp). Las del Z80 no
                 dependen de la placa: las corre nucleos/z80

El código que se genera sale de tus ROM: cada prueba lo escribe en una carpeta temporal y lo borra.
"""
import array
import concurrent.futures
import functools
import glob
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import unittest
import wave

import chasis  # pone tools/alta y placas/comun/tools en sys.path
import interruptores
import mame_guardado
import sets_desde_ficha

sys.path.insert(0, os.path.join(chasis.RAIZ, "tools", "oraculo"))
import oraculo  # noqa: E402

EXT = ".exe" if os.name == "nt" else ""
AQUI = os.path.dirname(os.path.abspath(__file__))
VALIDAR = os.path.join(chasis.RAIZ, "tools", "alta", "validar_juego.py")
ORACULO = os.path.join(chasis.RAIZ, "tools", "oraculo", "oraculo.py")
SST = os.path.join(chasis.RAIZ, "tools", "inventario", "m68k_sst.py")
SST_PRUEBAS = (1000058, 124)            # cuántas son y en cuántos archivos
UNA_MEZCLA = 960                        # muestras a 48 kHz: MAME mezcla 50 veces por segundo
SEMILLA = 7                             # otra que la de MAME, que es la 1
A_LA_VEZ = max(1, (os.cpu_count() or 1) // 3)       # la batería corre hasta tres carpetas de pruebas a la vez
OK_G3 = "criterio de G3 (0 instrucciones interpretadas fuera del código generado): OK (0 interpretadas,"



def leer(ruta):
    with open(ruta, encoding="utf-8") as f:
        return f.read()


def ejecutar(*orden, **kw):
    return subprocess.run([str(a) for a in orden], capture_output=True, encoding="utf-8", errors="replace", **kw)


def compuerta(n):
    """Una prueba de la compuerta n: se salta mientras ESTADO.md la dé por pendiente."""
    def envolver(prueba):
        @functools.wraps(prueba)
        def corre(self):
            if self.juego.estado.get(n) == "pendiente":
                self.skipTest("G%d está pendiente en el ESTADO.md de %s" % (n, self.juego.id))
            return prueba(self)
        return corre
    return envolver


def programa(ram, pila, desde, irqs, perro=None, manejadores=None, antes=(), vacio=None):
    """Un programa del 68000 inventado con el mapa de una placa, para probarla sin las ROM de ningún juego: un manejador por IRQ que la
    cuenta y la reconoce, y un bucle con una subrutina que toca el perro guardián hasta que ya hubo 150 de la primera IRQ.

      ram, pila     la RAM de trabajo y el SSP del reset
      desde         dónde empieza el código
      irqs          {nivel: la dirección que la reconoce al escribirla, [(dirección, byte)] si hay que escribir algo en concreto, o None
                    si la suelta la CPU}; la primera es la que se cuenta
      perro         la dirección del perro guardián
      manejadores   {nivel: dónde va su manejador}, si no puede ir detrás del código
      antes         [(dirección, byte)]: lo que hay que escribir para que haya IRQ
      vacio         una dirección sin dispositivo que se lee en el bucle
    """
    m = bytearray((desde + 0x400 + 0xFFF) // 0x1000 * 0x1000)

    def w(pc, *palabras):
        for p in palabras:
            struct.pack_into(">H", m, pc, p & 0xFFFF)
            pc += 2
        return pc

    def con(pc, codigo, direccion, *inmediatos):
        return w(pc, codigo, *inmediatos, direccion >> 16, direccion)

    w(0, pila >> 16, pila, desde >> 16, desde)
    for i, (nivel, reconoce) in enumerate(irqs.items()):
        manejador = (manejadores or {}).get(nivel, desde + 0x100 + 0x20 * i)
        w((24 + nivel) * 4, manejador >> 16, manejador)
        pc = con(manejador, 0x5279, ram + 2 * i)                        # addq.w #1,cuenta
        if isinstance(reconoce, list):
            for direccion, byte in reconoce:
                pc = con(pc, 0x13FC, direccion, byte)                   # move.b #byte,direccion
        elif reconoce is not None:
            pc = con(pc, 0x33C0, reconoce)                              # move.w d0,reconoce
        w(pc, 0x4E73)                                                   # rte

    pc = desde
    for direccion, byte in antes:
        pc = con(pc, 0x13FC, direccion, byte)                           # move.b #byte,direccion
    pc = w(pc, 0x46FC, 0x2000)                                          # move #$2000,sr
    bucle = pc
    pc = con(pc, 0x5279, ram + 0x10)                                    # addq.w #1,vueltas
    pc = w(pc, 0x6100, desde + 0x200 - (pc + 2))                        # bsr.w subrutina
    if perro is not None:
        pc = con(pc, 0x0C79, ram, 150)                                  # cmpi.w #150,la primera cuenta
        pc = w(pc, 0x6406)                                              # bcc.s +6
        pc = con(pc, 0x33C0, perro)                                     # move.w d0,perro
    if vacio is not None:
        pc = con(pc, 0x4A79, vacio)                                     # tst.w vacio
    w(pc, 0x6000, bucle - (pc + 2))                                     # bra.w bucle
    w(desde + 0x200, 0x0640, 0x0003, 0x4E75)                            # addi.w #3,d0 / rts
    return bytes(m)


def programa_z80(ram, pila, desde=0x100, vector=None, reconoce=(), perro=None, antes=(), vacio=None):
    """El mismo programa para una placa con un Z80, en las primeras 4 KB. Su IRQ es una sola:

      desde       dónde empieza el bucle; el manejador va en desde + 0x80 y la subrutina, en desde + 0x100
      vector      None, IM 1; o (dirección, puerto), IM 2: dónde está su entrada de la tabla, y el puerto por el que la placa espera
                  el byte bajo de esa dirección
      reconoce    [(dirección, byte)]: lo que hay que escribir para soltarla; nada si la suelta la CPU
      perro, antes, vacio     como en programa()
    """
    m = bytearray(0x1000)

    def w(pc, codigo, direccion=None):
        c = bytes.fromhex(codigo) + (struct.pack("<H", direccion) if direccion is not None else b"")
        m[pc:pc + len(c)] = c
        return pc + len(c)

    pc = w(0, "F3 31", pila)                                            # di / ld sp,pila
    for direccion, byte in antes:
        pc = w(w(pc, "3E %02X" % byte), "32", direccion)                # ld a,byte / ld (direccion),a
    if vector:
        donde, puerto = vector
        pc = w(pc, "3E %02X ED 47 3E %02X D3 %02X ED 5E" % (donde >> 8, donde & 0xFF, puerto))      # ld i,a / out (puerto),a / im 2
        m[donde:donde + 2] = struct.pack("<H", desde + 0x80)
    else:
        pc = w(pc, "ED 56")                                             # im 1
    pc = w(pc, "FB C3", desde)                                          # ei / jp desde
    if pc > 0x38:
        raise AssertionError("lo de `antes` no cabe delante de la rutina de IM 1")
    w(0x38, "C3", desde + 0x80)
    pc = w(w(desde, "2A", ram + 0x10), "23 22", ram + 0x10)             # ld hl,(vueltas) / inc hl / ld (vueltas),hl
    pc = w(pc, "CD", desde + 0x100)                                     # call subrutina
    if perro is not None:
        # ld hl,(cuenta) / ld de,-150 / add hl,de / jr c,+3 / ld (perro),a: con 16 bits, para que al dar la vuelta no vuelva a tocarlo
        pc = w(w(pc, "2A", ram), "11 6A FF 19 38 03 32", perro)
    if vacio is not None:
        pc = w(pc, "3A", vacio)                                         # ld a,(vacio)
    w(pc, "C3", desde)                                                  # jp desde
    pc = w(w(desde + 0x80, "F5 E5 2A", ram), "23 22", ram)              # push af / push hl / ld hl,(cuenta) / inc hl / ld (cuenta),hl
    for direccion, byte in reconoce:
        pc = w(w(pc, "3E %02X" % byte), "32", direccion)                # ld a,byte / ld (direccion),a
    w(pc, "E1 F1 FB ED 4D")                                             # pop hl / pop af / ei / reti
    w(desde + 0x100, "C6 03 C9")                                        # add a,3 / ret
    return bytes(m)


# Lo que hace programa_6809 en cada CPU de la familia, en hexadecimal: @ es la dirección o el salto, %02X el byte y el número de banco
KONAMI = dict(
    pila="48 @",                                        # lds #pila
    escribir="10 %02X 3A 07 @",                         # lda #byte / sta direccion
    abrir="3C AF A8 07 @",                              # andcc #~(I|F) / jmp desde
    contar="C7 07 @",                                   # incw cuenta
    llamar="AB @",                                      # lbsr subrutina
    al_banco="%s A9 07 @",                              # ... / jsr ventana
    en_banco="14 %02X 8F",                              # adda #banco / rts
    si_van_pocas="41 07 @ 4A 00 96 62 04",              # ldd la primera cuenta / cmpd #150 / bcc +4
    leer="12 07 @",                                     # lda direccion
    volver="68 @",                                      # lbra bucle
    subrutina="54 00 03 8F",                            # addd #3 / rts
    entrar="", salir_antes="0C 02", salir="0E 02 9F")   # pshs a / puls a / rti
MC6809 = dict(
    pila="10 CE @",
    escribir="86 %02X B7 @",
    abrir="1C AF 7E @",
    contar="FC @ C3 00 01 FD @",                        # ldd cuenta / addd #1 / std cuenta
    llamar="17 @",
    al_banco="%s BD @",
    en_banco="8B %02X 39",
    si_van_pocas="FC @ 10 83 00 96 24 03",
    leer="B6 @",
    volver="16 @",
    subrutina="C3 00 03 39",
    entrar="34 06", salir_antes="", salir="35 06 3B")   # pshs d / puls d / rti


def programa_6809(c, ventana, poner_banco, ram, pila, irqs, rom, desde=0x8100, perro=None, antes=(), vacio=None):
    """El mismo programa para una placa con una CPU de la familia del 6809: una imagen de `rom` bytes con los bancos uno tras otro y la
    parte fija (0x8000-0xFFFF) al final. El bucle también llama a los bancos 1 y 2.

      c             KONAMI o MC6809
      ventana       (dirección, tamaño) de la del banco
      poner_banco   el código que pone el banco n, como función
      desde         dónde empieza el bucle; la subrutina va en desde + 0x80 y los manejadores, desde desde + 0x100
      irqs          {nivel: [(dirección, byte)]}: 1, la IRQ; 2, la FIRQ, y 3, la NMI, con lo que hay que escribir para soltarla
      perro         la dirección que lo toca al leerla
      antes, vacio     como en programa()
    """
    m = bytearray(rom)
    fija = rom - 0x10000

    def w(pc, codigo, palabra=0):
        b = bytes.fromhex(codigo.replace("@", "%04X" % (palabra & 0xFFFF)))
        m[fija + pc:fija + pc + len(b)] = b
        return pc + len(b)

    def escribir(pc, pares):
        for direccion, byte in pares:
            pc = w(pc, c["escribir"] % byte, direccion)
        return pc

    pc = escribir(w(0x8000, c["pila"], pila), antes)
    w(pc, c["abrir"], desde)
    w(0xFFFE, "@", 0x8000)
    pc = w(desde, c["contar"], ram + 0x10)
    pc = w(pc, c["llamar"], desde + 0x80 - (pc + 3))
    for banco in (1, 2):
        pc = w(pc, c["al_banco"] % poner_banco(banco), ventana[0])
        en_banco = bytes.fromhex(c["en_banco"] % banco)
        m[banco * ventana[1]:banco * ventana[1] + len(en_banco)] = en_banco
    if perro is not None:
        pc = w(w(pc, c["si_van_pocas"], ram), c["leer"], perro)
    if vacio is not None:
        pc = w(pc, c["leer"], vacio)
    w(pc, c["volver"], desde - (pc + 3))
    w(desde + 0x80, c["subrutina"])
    for i, (nivel, reconoce) in enumerate(irqs.items()):
        manejador = desde + 0x100 + 0x20 * i
        w({1: 0xFFF8, 2: 0xFFF6, 3: 0xFFFC}[nivel], "@", manejador)
        pc = w(w(w(manejador, c["entrar"]), c["contar"], ram + 2 * i), c["salir_antes"])
        w(escribir(pc, reconoce), c["salir"])
    return bytes(m)


def programa_konami(rom=0x80000, **mas):
    """programa_6809() con la CPU Konami, que pone el banco con SETLN: son de 8 KB, desde 0x6000."""
    return programa_6809(KONAMI, (0x6000, 0x2000), lambda n: "38 %02X" % n, rom=rom, **mas)


def programa_m6809(ventana, puerto, **mas):
    """programa_6809() con un 6809. puerto: (dirección, bit, lo demás), lo que hay que escribir para poner el banco: n << bit | lo demás."""
    direccion, bit, fijo = puerto
    return programa_6809(MC6809, ventana, lambda n: "86 %02X B7 %04X" % (n << bit | fijo, direccion), **mas)


# Lo que cambia con la CPU principal: la macro con que se compila (placas/comun/src/cpu.h), su recompilador, su programa inventado y dónde
# queda en la ROM el bucle de ese programa
CPUS = {
    "m68k": ([], "m68k_gen", programa, lambda p: p["desde"]),
    "konami": (["-DPLACA_CPU_KONAMI"], "konami_gen", programa_konami, lambda p: p.get("rom", 0x80000) - 0x10000 + p.get("desde", 0x8100)),
    "m6809_placa": (["-DPLACA_CPU_M6809"], "m6809_gen", programa_m6809, lambda p: p["rom"] - 0x10000 + p.get("desde", 0x8100)),
    "z80": (["-DPLACA_CPU_Z80"], "z80_gen", programa_z80, lambda p: p.get("desde", 0x100)),
}


class Juego:
    """Lo que las pruebas necesitan saber de un juego, sacado de su carpeta."""

    def __init__(self, carpeta):
        self.carpeta = os.path.abspath(carpeta)
        self.id = os.path.basename(self.carpeta)
        cmake = leer(self.en("CMakeLists.txt"))
        propios = re.search(r"^\w+_juego\(%s ([^)]*)\)" % re.escape(self.id), cmake, re.MULTILINE)     # los que agrega a los de la placa
        compartida = re.search(r'^include\("\$\{CMAKE_CURRENT_SOURCE_DIR\}/\.\./\.\./(placas/(?!comun/)[^"]+)"\)', cmake, re.MULTILINE)
        if compartida:
            cmake = leer(os.path.join(chasis.RAIZ, compartida.group(1)))
        llamada = re.search(r"^ *arcade_placa_propia\((?:%s|\$\{id\}) (?:PLACA (\S+) )?([^)]*)\)" % re.escape(self.id), cmake, re.MULTILINE)
        if not llamada:
            raise AssertionError("el CMakeLists.txt de %s no llama arcade_placa_propia(%s ...)" % (self.id, self.id))
        # Las mismas reglas que placa_propia.cmake
        self.placa = llamada.group(1) and os.path.join(chasis.RAIZ, "placas", llamada.group(1))

        def de_la_placa(*partes):
            return sorted(glob.glob(os.path.join(self.placa, *partes))) if self.placa else []

        nombres = llamada.group(2).replace("${ARGN}", propios.group(1) if propios else "").split()
        nucleos = [os.path.join(chasis.NUCLEOS, n) for n in nombres]
        self.cpu = next(c for c in CPUS if c in nombres)
        self.driver = [self.en("driver.c")] + de_la_placa("src", "*_driver.c")
        self.run = [self.en("tools", self.id + "run.c")] + de_la_placa("tools", "*run.c")
        self.recomp = (de_la_placa("tools", "*recomp.c") or [self.en("tools", self.id + "recomp.c")])[0]
        self.regiones = (de_la_placa("tools", "regiones.py") or [self.en("tools", "regiones.py")])[0]
        self.tabla = os.path.basename(glob.glob(self.en("src", "*_sets.c"))[0])
        self.pruebas = glob.glob(self.en("tests", "test_%s.c" % self.id)) + de_la_placa("tests", "test_*.c")
        self.fuentes = [f for f in sorted(glob.glob(self.en("src", "*.c"))) + de_la_placa("src", "*.c") if f not in self.driver] + chasis.FUENTES
        if "arcade_reparto(" in cmake:
            self.fuentes.append(chasis.REPARTO)
        self.fuentes += [f for n in nucleos for f in sorted(glob.glob(os.path.join(n, "*.c"))) if not os.path.basename(f).startswith("test_")]
        self.incluir = [self.en("src")] + ([os.path.join(self.placa, d) for d in ("src", "tools")] if self.placa else [])
        self.incluir += chasis.INCLUIR + nucleos + ([os.path.join(chasis.NUCLEOS, "m68k")] if self.cpu != "m68k" else [])
        self.definir, generador, self.programa, self.inicio_del_programa = CPUS[self.cpu]
        self.generador = os.path.join(chasis.NUCLEOS, generador)
        self.macro = self.id.upper()
        self.macro_recomp = os.path.basename(self.recomp)[:-len("recomp.c")].upper()
        self.sets = {s["set"]: s for s in json.loads(leer(self.en("juego.json")))["sets"]}
        self.padre = next(iter(self.sets))
        self.estado = chasis.compuertas_de(self.carpeta)

    def en(self, *partes):
        return os.path.join(self.carpeta, *partes)


class Compilador:
    """Compila los programas de un juego. Los objetos de la placa se hacen una sola vez. Si varios hilos compilan, van por turnos: cada tanda ya
    usa todos los procesadores, y dos a la vez gastarían el doble de memoria."""

    def __init__(self, juego, carpeta):
        self.cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not self.cc:
            raise unittest.SkipTest("sin compilador de C")
        self.juego, self.carpeta, self.n, self.turno = juego, carpeta, 0, threading.RLock()
        self.placa = self.objetos(juego.fuentes)

    def objetos(self, fuentes, opciones=(), incluir=(), generado=False):
        # C11 y no C99: hay núcleos que repiten el typedef de u8 de su placa, igual. En Linux clang lo avisa con C99, y aquí un aviso es un fallo
        orden = [self.cc, "-std=c11", "-D_CRT_SECURE_NO_WARNINGS"] + self.juego.definir
        # El código generado trae etiquetas y variables sin usar: es lo esperable
        orden += ["-O1", "-w"] if generado else ["-O2", "-Wall", "-Wextra"]
        for d in list(incluir) + self.juego.incluir:
            orden += ["-I", d]

        def una(par):
            i, fuente = par
            o = os.path.join(self.carpeta, "%04d.o" % i)
            c = ejecutar(*orden, *opciones, "-c", "-o", o, fuente)
            if c.returncode or ("clang" in os.path.basename(self.cc) and c.stderr.strip()):
                raise AssertionError("%s:\n%s" % (fuente, c.stderr))
            return o

        with self.turno, concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as hilos:
            desde, self.n = self.n, self.n + len(fuentes)
            return list(hilos.map(una, enumerate(fuentes, desde)))

    def programa(self, nombre, fuentes, opciones=(), incluir=(), mas=()):
        """El ejecutable con esas fuentes, la placa y los objetos de `mas`."""
        exe = os.path.join(self.carpeta, nombre + EXT)
        c = ejecutar(self.cc, "-o", exe, *self.objetos(fuentes, opciones, incluir), *mas, *self.placa, *([] if os.name == "nt" else ["-lm"]))
        if c.returncode:
            raise AssertionError(c.stderr)
        return exe

    def run(self, gen=None, set_=None):
        """<id>run; con `gen`, la carpeta del código recompilado de `set_`, también con él."""
        fuentes = self.juego.run + [chasis.RUN]
        if not gen:
            return self.programa(self.juego.id + "run", fuentes)
        generadas = [os.path.join(gen, n) for n in sorted(os.listdir(gen)) if n == "dispatch.c" or re.fullmatch(r"code_\d\d\.c", n)]
        return self.programa("run-%s" % os.path.basename(gen), fuentes,
                             ["-D%s_CON_RECOMP" % self.juego.macro_recomp,
                              '-D%s_SET_RECOMP="%s"' % (self.juego.macro_recomp, set_ or self.juego.padre)],
                             [gen], self.objetos(generadas + [chasis.RECOMP], incluir=[gen], generado=True))


class Compuertas(chasis.TablaDeLaFicha):
    """Se combina con unittest.TestCase. Lo que un juego puede poner:"""

    JUEGO = None                    # su carpeta. Lo único obligatorio
    LECTURAS = ""                   # direcciones sin dispositivo que tienen que leerse como en MAME (hexadecimales, con comas)
    INSTRUCCIONES = 200000          # las que la CPU corre desde el reset de cada set, sin IRQ, sin dar ninguna excepción
    ARRANQUE = 300                  # los fotogramas que el juego pasa sin IRQ al encender
    CUADROS, CUADROS_CLON = 6000, 600           # los que se comparan con el volcado de MAME, del padre y de cada clon
    FOTOGRAMAS_TIEMPOS = 1500       # en los que se miden los ciclos
    CICLOS_IRQ = {6}                # cuánto después que MAME se anota la lectura del vector, y el toque del perro guardián
    CICLOS_PERRO = {4}
    CAPTURAS = (3000, 100)          # las de cada set: hasta qué fotograma y cada cuántos
    # Las partidas de G6: {nombre: (opciones de <id>run, variables del guion de MAME)}. La primera es también la de G3
    PARTIDAS = {}
    CUADROS_PARTIDA = 6000          # los que se comparan con MAME
    CON_DIPS = None                 # la de las partidas con otros interruptores, como las de PARTIDAS. Sin ella, la primera
    CUADROS_DIPS = 2500             # y sus cuadros
    CUADROS_LARGA = 12000           # y los que corre cada set, sin MAME
    CON_TRAZA = ()                  # los sets que en G3 necesitan la traza de una partida, porque el análisis no ve todo su código
    CUADROS_DRIVER = 2100           # cuando la prueba del driver ya está jugando
    DESFASE_AUDIO = 0               # cuántas muestras después que en MAME puede empezar el primer sonido
    PROGRAMA = None                 # los argumentos del programa inventado de su CPU: programa(), programa_z80(), programa_konami()...

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls.juego = Juego(cls.JUEGO)
        cls.TABLA, cls.N_SETS = cls.juego.tabla, len(cls.juego.sets)
        cls.LEIDAS = set(sets_desde_ficha.modulo_de(cls.juego.regiones).REGIONES)
        cls.dir = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.dir.cleanup)
        cls.compilador = Compilador(cls.juego, cls.dir.name)
        cls.corre = cls.compilador.run()

    # -- Utilidades, también para las pruebas propias de cada juego ----------------------------------------------------------------
    def tmp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        return d.name

    def vaciar(self, tmp):
        shutil.rmtree(tmp, ignore_errors=True)

    def roms(self):
        variable = self.juego.macro + "_ROMS"
        carpeta = os.environ.get(variable)
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define %s con la carpeta del set %s (los clones, en subcarpetas)" % (variable, self.juego.id))
        return os.path.abspath(carpeta)

    def correr(self, *opciones, exe=None, codigo=0, **kw):
        r = ejecutar(exe or self.corre, *opciones, timeout=1800, **kw)
        self.assertEqual(r.returncode, codigo, (r.stdout + r.stderr)[-6000:])
        return r.stdout

    def sets(self):
        """Los sets que se prueban: todos o, con SOLO_PADRE=1, el padre."""
        return [self.juego.padre] if os.environ.get("SOLO_PADRE") == "1" else list(self.juego.sets)

    def a_la_vez(self, casos, trabajo):
        """trabajo(*valores) de cada caso ({nombre: valor}), varios a la vez y cada uno en su subTest: si uno falla, los demás siguen y se dice
        cuál fue. Es para lo que recorre los sets sin MAME, que gasta demasiada memoria para correr varias veces a la vez."""
        with concurrent.futures.ThreadPoolExecutor(A_LA_VEZ) as hilos:
            for caso, hecho in [(c, hilos.submit(trabajo, *c.values())) for c in casos]:
                with self.subTest(**caso):
                    hecho.result()

    def sin_reinicios(self, salida):
        """El resumen de <id>run dice los del perro guardián."""
        self.assertRegex(salida, r"reinicios\D*0\b")

    def con_mame(self):
        """(el ejecutable de MAME, su -rompath), o salta la prueba."""
        roms, mame = self.roms(), os.environ.get("MAME_EXE")
        if not mame or not os.path.isfile(mame):
            self.skipTest("define MAME_EXE con el ejecutable de MAME 0.289")
        rompath = os.environ.get("MAME_ROMPATH")
        if not rompath:
            if os.path.basename(roms) != self.juego.id:
                self.skipTest("la carpeta de ROM tiene que llamarse %s, o MAME_ROMPATH decir dónde están" % self.juego.id)
            rompath = "%s;%s" % (roms, os.path.dirname(roms))
        return mame, rompath

    def mame(self, s, guion, carpeta, *opciones, **entorno):
        """Corre MAME con un guion de mame/ (o el de esa ruta) en `carpeta`, donde deja lo suyo. MAME_DIP no es del guion: pone unos
        interruptores antes de encender («puerto máscara de_fábrica valor», en hexadecimal, separados por comas). Lo que pone un guion se
        ve desde el cuadro 1, y hay juegos que los leen antes."""
        mame, rompath = self.con_mame()
        dip = entorno.pop("MAME_DIP", None)
        if dip:
            interruptores.poner_en_mame(carpeta, s, dip)
        limpio = {c: v for c, v in os.environ.items() if not c.startswith("MAME_")}
        r = mame_guardado.correr([mame, s, "-rompath", rompath, "-noreadconfig", "-video", "none", "-sound", "none", "-nothrottle", "-skip_gameinfo",
                                  "-autoboot_delay", "0", "-seconds_to_run", "900", "-autoboot_script", self.juego.en("mame", guion), *opciones],
                                 carpeta, dict(limpio, **{c: str(v) for c, v in entorno.items()}), {s, self.juego.padre}, 1800)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertNotIn("ERROR", r.stdout)

    def sin_el_ultimo_del_sonido(self, ruta, cuadros):
        """MAME cierra su volcado al entrar la CPU en la última IRQ, antes de que la CPU de sonido corra ese tramo: lo que ella
        escribe en el último cuadro no se compara."""
        copia = ruta + ".sin_ultimo"
        with open(ruta, encoding="utf-8") as f, open(copia, "w", encoding="utf-8", newline="\n") as g:
            g.writelines(x for x in f if not x.startswith("W %d audio " % cuadros))
        os.replace(copia, ruta)         # los dos juntos, en una partida larga, son casi 1 GB
        return ruta

    def volcados_iguales(self, ref, nuestro, cuadros):
        """Los dos volcados del oráculo, sin ninguna diferencia en las regiones ni en los sucesos."""
        c = ejecutar(sys.executable, "-I", ORACULO, "comparar", "--json", self.sin_el_ultimo_del_sonido(ref, cuadros),
                     self.sin_el_ultimo_del_sonido(nuestro, cuadros))
        self.assertIn(c.returncode, (0, 1), c.stdout[-4000:] + c.stderr)
        j = json.loads(c.stdout)
        self.assertEqual(j["errores"], [])
        self.assertEqual({x["region"]: x["distintos"] for x in j["regiones"] if x["distintos"]}, {})
        self.assertEqual(j["cuadros_comunes"], cuadros)
        self.assertEqual([f["flujo"] for f in j["flujos"] if f["distintos"] or f["eventos_a"] != f["eventos_b"]], [])
        self.assertTrue(j["regiones"] and any(f["eventos_a"] for f in j["flujos"]), "el volcado no compara nada")
        return j

    def audios_iguales(self, ref, nuestro, mudo=False):
        """El WAV de MAME (mono o estéreo) y el nuestro, muestra a muestra desde el primer sonido. MAME puede perder parte de una
        mezcla antes de él: hasta dónde lo dice DESFASE_AUDIO. Al final sobra o falta a lo más una mezcla, según dónde salió cada uno, y
        la última de MAME no se compara: al cerrarse la hace con lo que lleva, aunque le falte emular su final. Con `mudo`, vale que los dos
        sean silencio."""
        def muestras(ruta):
            with wave.open(ruta, "rb") as w:
                self.assertEqual(w.getsampwidth(), 2, ruta)
                a = array.array("h", w.readframes(w.getnframes()))
                return a if w.getnchannels() == 2 else array.array("h", (v for v in a for _ in range(2)))
        a, b = muestras(ref), muestras(nuestro)
        pa, pb = (next((i // 2 for i, v in enumerate(x) if v), None) for x in (a, b))
        if mudo and pa is None and pb is None:
            return
        self.assertIsNotNone(pa, "MAME grabó silencio")
        self.assertIsNotNone(pb, "el nuestro es silencio")
        self.assertTrue(0 <= pb - pa <= self.DESFASE_AUDIO, "el primer sonido de MAME está en la muestra %d y el nuestro en %d" % (pa, pb))
        a, b = a[2 * pa:], b[2 * pb:]
        self.assertLessEqual(abs(len(a) - len(b)), 2 * UNA_MEZCLA)
        n = min(len(a) - 2 * UNA_MEZCLA, len(b))
        self.assertGreater(n, 0, "la grabación es demasiado corta")
        if a[:n] != b[:n]:
            i = next(i for i in range(n) if a[i] != b[i])
            self.fail("el audio difiere desde la muestra %d de MAME (%.3f s): MAME %d, nosotros %d" % (pa + i // 2, (pa + i // 2) / 48000,
                                                                                                       a[i], b[i]))

    def como_mame(self, s, cuadros, opciones=(), entorno=None, exe=None, sonido=True, mudo=False):
        """El volcado del oráculo y, desde G5, el audio de una corrida son los de MAME. Sin `sonido`, solo el volcado."""
        tmp, roms = self.tmp(), self.roms()
        try:
            ref, nuestro = os.path.join(tmp, "mame"), os.path.join(tmp, "nuestro")
            sonido = sonido and self.juego.estado.get(5) != "pendiente"
            self.mame(s, "volcado_cuadros.lua", tmp, *(["-wavwrite", ref + ".wav"] if sonido else []),
                      **dict(entorno or {}, MAME_VOLCADO=ref + ".txt", MAME_IRQS=cuadros))
            self.correr(roms, "--set", s, "--frames", cuadros + self.ARRANQUE, "--dump-frames", nuestro + ".txt", "--dump-samples", cuadros,
                        *(["--wav", nuestro + ".wav"] if sonido else []), *opciones, exe=exe)
            self.volcados_iguales(ref + ".txt", nuestro + ".txt", cuadros)
            if sonido:
                self.audios_iguales(ref + ".wav", nuestro + ".wav", mudo)
        finally:
            self.vaciar(tmp)        # sin esperar a los demás sets de la prueba: así una partida larga no llena el disco

    def capturas_como_mame(self, s, frames, cada, opciones=(), entorno=None, guion="captura.lua", desde=0):
        """Las capturas de MAME y las de `<id>run --png`, píxel a píxel. Con `desde`, las de un guion que empieza después de ese fotograma."""
        tmp, roms = self.tmp(), self.roms()
        nuestras = os.path.join(tmp, "nuestras")
        os.mkdir(nuestras)
        # -norotate: la imagen, como la dibuja el circuito, también si el monitor va girado
        self.mame(s, guion, tmp, "-norotate", **dict(entorno or {}, MAME_CADA=cada, MAME_CUADROS=frames - 1))
        self.correr(roms, "--set", s, "--frames", frames, "--png", nuestras, "--cada", cada, *opciones)
        r = oraculo.imagenes(os.path.join(tmp, "snap", s), nuestras, cada, primero=desde + cada)
        self.assertEqual(len(r["capturas"]), (frames - desde) // cada)
        self.assertTrue(r["iguales"], [(c["archivo"], c["distintos"]) for c in r["capturas"] if c["distintos"]][:8] or r["errores"])

    def recompilar(self, nombre, *opciones):
        """La carpeta con el código que genera <id>recomp."""
        with self.compilador.turno:
            if not hasattr(type(self), "recomp"):
                gen = self.juego.generador
                fuente = os.path.join(gen, os.path.basename(gen) + ".c")
                type(self).recomp = self.compilador.programa(self.juego.id + "recomp", [self.juego.recomp, fuente], incluir=[gen])
        carpeta = os.path.join(self.dir.name, "gen-" + nombre)
        self.correr(*opciones, "-o", carpeta, exe=self.recomp)
        return carpeta

    # -- G0 y G1: la ficha y las ROM ----------------------------------------------------------------------------------------------
    def test_g0_la_carpeta_pasa_el_validador(self):
        r = ejecutar(sys.executable, "-I", VALIDAR, self.juego.carpeta)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    @compuerta(1)
    def test_g1_lo_que_se_usa_mal_o_no_tiene_rom_se_dice(self):
        self.correr(codigo=2)
        self.correr(".", "--no-existe", codigo=2)
        self.assertIn("%s: FALLA: no se pudo abrir" % self.juego.id, self.correr(os.path.join(self.tmp(), "no"), "--comprobar", codigo=1))

    @compuerta(1)
    def test_g1_las_pruebas_en_c_de_la_placa(self):
        if not self.juego.pruebas:
            self.skipTest("%s no tiene pruebas propias en C" % self.juego.id)
        for fuente in self.juego.pruebas:
            nombre = os.path.basename(fuente)[:-2]
            with self.subTest(prueba=nombre):
                exe = self.compilador.programa(nombre, [fuente], incluir=[os.path.join(chasis.RAIZ, "frontal"), self.juego.carpeta])
                self.assertRegex(self.correr(self.tmp(), exe=exe), r"\d+ comprobaciones, 0 fallos")

    @compuerta(1)
    def test_g1_las_rom_de_cada_set_y_la_cpu_desde_el_reset(self):
        n, todos = len(self.sets()), len(self.juego.sets)
        salida = self.correr(self.roms(), "--comprobar", *(["--todos"] if n == todos else []), "--instrucciones", self.INSTRUCCIONES)
        if n == todos:
            self.assertIn("%d de %d sets correctos" % (n, n), salida)
        self.assertEqual(salida.count(" %d instrucciones: " % self.INSTRUCCIONES), n)

    @compuerta(1)
    def test_g1_las_rom_y_las_lecturas_son_las_de_mame(self):
        self.con_mame()
        roms = self.roms()
        for s in self.sets():
            with self.subTest(set=s):
                tmp = self.tmp()
                de_mame, nuestro = os.path.join(tmp, "mame"), os.path.join(tmp, "nuestro")
                # Las demás regiones, con el padre: pueden ser varios MB
                self.mame(s, "volcar_programa.lua", tmp, MAME_SALIDA=de_mame, MAME_LECTURAS=self.LECTURAS,
                          MAME_REGIONES=int(s == self.juego.padre))
                salida = self.correr(roms, "--comprobar", "--set", s, "--volcar", nuestro, *(["--leer", self.LECTURAS] if self.LECTURAS else []))
                regiones = [r[len(de_mame):] for r in glob.glob(de_mame + ".*") if not r.endswith(".txt")]
                if s == self.juego.padre:
                    self.assertEqual(sorted(regiones), sorted(r[len(nuestro):] for r in glob.glob(nuestro + ".*")))
                for r in regiones:
                    with open(de_mame + r, "rb") as a, open(nuestro + r, "rb") as b:
                        suya, mia = a.read(), b.read()
                    self.assertTrue(suya and suya == mia, "la región %s no es la de MAME (%d y %d bytes)" % (r, len(suya), len(mia)))
                self.assertEqual([x for x in salida.splitlines() if x.startswith("leer ")], leer(de_mame + ".txt").splitlines())

    @compuerta(1)
    def test_g1_el_68000_con_la_cabecera_de_la_placa_pasa_las_sst(self):
        if self.juego.cpu != "m68k":
            self.skipTest("la CPU principal de %s no es un 68000: la suya la prueba nucleos/%s" % (self.juego.id, self.juego.cpu))
        carpeta = os.environ.get("SST_M68K")
        if not carpeta or not os.path.isdir(carpeta):
            self.skipTest("define SST_M68K con la carpeta testroms/680x0/68000/v1 de las SingleStepTests")
        tmp = self.tmp()
        cuentas = os.path.join(tmp, "cuentas.json")
        host = next(d for d in self.juego.incluir if os.path.isfile(os.path.join(d, "m68k_host.h")))
        cabeceras = [x for d in self.juego.incluir if d != host for x in ("--incluir", d)]
        r = ejecutar(sys.executable, "-I", SST, "--sst", carpeta, "--nucleo", os.path.join(chasis.NUCLEOS, "m68k"), "--host", host,
                     *cabeceras, "--modo", "interprete", "--trabajo", tmp, "--json", cuentas, "--cc", os.path.basename(self.compilador.cc))
        self.assertIn(r.returncode, (0, 1), r.stdout + r.stderr)
        c = json.loads(leer(cuentas)).values()
        self.assertEqual((sum(x["pasan"] for x in c), sum(x["pruebas"] for x in c), len(c)), (SST_PRUEBAS[0],) + SST_PRUEBAS)

    # -- G2: el arranque ------------------------------------------------------------------------------------------------------------
    @compuerta(2)
    def test_g2_cada_set_arranca_y_dos_corridas_dan_lo_mismo(self):
        roms = self.roms()
        for s in self.sets():
            with self.subTest(set=s):
                volcados = [os.path.join(self.tmp(), "v.txt") for _ in range(2)]
                for v in volcados:
                    self.sin_reinicios(self.correr(roms, "--set", s, "--frames", 500 + self.ARRANQUE, "--dump-frames", v))
                self.assertEqual(leer(volcados[0]), leer(volcados[1]))
                r = ejecutar(sys.executable, "-I", VALIDAR, self.juego.carpeta, "--volcado", volcados[0])     # las regiones de la ficha
                self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    @compuerta(2)
    def test_g2_y_g5_cada_set_corre_como_en_mame(self):
        self.con_mame()
        for s in self.sets():
            with self.subTest(set=s):
                self.como_mame(s, self.CUADROS if s == self.juego.padre else self.CUADROS_CLON)

    @compuerta(2)
    def test_g2_las_irq_y_el_perro_guardian_caen_en_los_ciclos_de_mame(self):
        tmp, n = self.tmp(), self.FOTOGRAMAS_TIEMPOS
        a, b = os.path.join(tmp, "mame"), os.path.join(tmp, "nuestro")
        self.mame(self.juego.padre, "medir_tiempos.lua", tmp, MAME_IRQ=a + ".irq", MAME_WD=a + ".wd", MAME_FOTOGRAMAS=n)
        con_perro = os.path.exists(a + ".wd")
        self.correr(self.roms(), "--frames", n, "--medir-irq", b + ".irq", *(["--medir-watchdog", b + ".wd"] if con_perro else []))
        for ext, desfases in ((".irq", self.CICLOS_IRQ), (".wd", self.CICLOS_PERRO))[:1 + con_perro]:
            de_mame, nuestras = ([x.split() for x in leer(r + ext).splitlines()] for r in (a, b))
            self.assertGreater(len(de_mame), n // 2, ext)
            # MAME sale en el vblank que cierra el último fotograma: si la IRQ es la de ese vblank, solo la nuestra llega a anotarse
            self.assertIn(len(nuestras) - len(de_mame), (0, 1), ext)
            nuestras = nuestras[:len(de_mame)]
            # El ciclo es el penúltimo dato. Nada más puede cambiar: ni el nivel ni el PC apilado de una IRQ (el PC de un toque sí,
            # porque MAME da el de la instrucción siguiente)
            if ext == ".irq":
                self.assertEqual([x[:-2] + x[-1:] for x in de_mame], [x[:-2] + x[-1:] for x in nuestras])
            self.assertLessEqual({int(y[-2]) - int(x[-2]) for x, y in zip(de_mame, nuestras)}, desfases, ext)

    # -- G3: el código recompilado ----------------------------------------------------------------------------------------------------
    @compuerta(3)
    def test_g3_un_programa_inventado_corre_igual_recompilado(self):
        if not self.PROGRAMA:
            self.skipTest("%s no da los argumentos de programa()" % self.juego.id)
        tmp = self.tmp()
        imagen = os.path.join(tmp, "programa.bin")
        with open(imagen, "wb") as f:
            f.write(self.juego.programa(**self.PROGRAMA))
        exe = self.compilador.run(self.recompilar("inventado", "--imagen", imagen))
        salida = self.correr("--imagen", imagen, "--mode", "validate", "--frames", 400, "--sin-entrada", exe=exe)
        self.assertIn("sin diferencias en 400 fotogramas", salida)
        self.assertIn(OK_G3, salida)
        if self.PROGRAMA.get("perro") is not None:
            self.assertRegex(salida, r"reinicios\D*[1-9]")      # pasó por el reinicio dentro del código generado
        volcados = []
        for modo in ("interp", "recomp"):
            v = os.path.join(tmp, modo + ".txt")
            self.correr("--imagen", imagen, "--mode", modo, "--frames", 400, "--dump-frames", v, exe=exe)
            volcados.append(leer(v))
        self.assertIn("\nH 300 ", volcados[0])
        self.assertEqual(volcados[0], volcados[1])
        # la traza del intérprete la entiende el generador, también sin lo que él descubre solo
        traza = os.path.join(tmp, "programa.trace")
        self.correr("--imagen", imagen, "--frames", 400, "--trace", traza)
        self.assertIn("00:%06X" % self.juego.inicio_del_programa(self.PROGRAMA), leer(traza).split())
        self.recompilar("con_traza", "--imagen", imagen, "--no-tables", "--no-spec", "--trace", traza)

    @compuerta(3)
    def test_g3_cada_set_recompilado_corre_como_el_interprete(self):
        roms = self.roms()
        partida = next(iter(self.PARTIDAS), None) if self.juego.estado.get(6) != "pendiente" else None

        def comprobar(s):
            traza = []
            if s in self.CON_TRAZA:                             # con otra semilla: lo que vale es que cubra una partida que no vio
                traza = ["--trace", os.path.join(self.tmp(), "partida.trace")]
                self.correr(roms, "--set", s, "--frames", self.CUADROS_LARGA, "--seed", 1, *self.partida(s, partida), *traza)
            gen = self.recompilar(s, roms, "--set", s, *traza)
            exe = self.compilador.run(gen, s)
            for cuadros, opciones in [(3000, ())] + ([(self.CUADROS_LARGA, self.partida(s, partida))] if partida else []):
                salida = self.correr(roms, "--set", s, "--mode", "validate", "--frames", cuadros, "--seed", SEMILLA, *opciones, exe=exe)
                self.assertIn("sin diferencias en %d fotogramas" % cuadros, salida)
                self.assertIn(OK_G3, salida)
            if s == self.juego.padre:
                self.volcados_del_recompilado(roms, exe)
            shutil.rmtree(gen)
        self.a_la_vez([{"set": s} for s in self.sets()], comprobar)

    def volcados_del_recompilado(self, roms, exe):
        """El volcado, el audio y los ciclos de las IRQ del código recompilado son los del intérprete."""
        tmp = self.tmp()
        for modo in ("interp", "recomp"):
            v = os.path.join(tmp, modo)
            self.correr(roms, "--mode", modo, "--frames", 3000 + self.ARRANQUE, "--dump-frames", v + ".txt", "--dump-samples", 3000,
                        "--wav", v + ".wav", "--medir-irq", v + ".irq", exe=exe)
        for ext in (".txt", ".wav", ".irq"):
            with open(os.path.join(tmp, "interp" + ext), "rb") as a, open(os.path.join(tmp, "recomp" + ext), "rb") as b:
                self.assertTrue(a.read() == b.read(), "el %s del código recompilado no es el del intérprete" % ext)

    # -- G4: el vídeo -----------------------------------------------------------------------------------------------------------------
    @compuerta(4)
    def test_g4_las_capturas_de_cada_set_son_las_de_mame(self):
        self.con_mame()
        for s in self.sets():
            with self.subTest(set=s):
                self.capturas_como_mame(s, *self.CAPTURAS)

    @compuerta(4)
    def test_g4_un_fotograma_tras_otro_es_el_de_mame(self):
        self.capturas_como_mame(self.juego.padre, 600, 1)

    # -- G6: la partida -----------------------------------------------------------------------------------------------------------------
    def partida(self, s, nombre):
        """Las opciones de <id>run para esa partida, sin más jugadores que los del set."""
        opciones = list(self.PARTIDAS[nombre][0])
        if "--jugadores" in opciones:
            i = opciones.index("--jugadores") + 1
            opciones[i] = min(int(opciones[i]), self.juego.sets[s]["jugadores"])
        return opciones

    @compuerta(6)
    def test_g6_cada_set_juega_una_partida_larga_sin_reinicios(self):
        roms = self.roms()
        self.assertTrue(self.PARTIDAS, "G6 no tiene ninguna partida")
        self.a_la_vez([{"set": s, "partida": p} for s in self.sets() for p in self.PARTIDAS],
                      lambda s, p: self.sin_reinicios(self.correr(roms, "--set", s, "--frames", self.CUADROS_LARGA, *self.partida(s, p))))

    @compuerta(6)
    def test_g6_las_partidas_son_las_de_mame(self):
        self.con_mame()
        larga = int(os.environ.get("CUADROS_PARTIDA", 0))
        if larga:                       # la medida larga con la que se cierra G6: solo el volcado y el audio, y en todos los sets
            for s in self.sets():
                for p, (_, entorno) in self.PARTIDAS.items():
                    with self.subTest(set=s, partida=p):
                        entorno = dict(entorno)
                        if "MAME_JUGADORES" in entorno:         # los mismos que partida()
                            entorno["MAME_JUGADORES"] = min(int(entorno["MAME_JUGADORES"]), self.juego.sets[s]["jugadores"])
                        self.como_mame(s, larga, self.partida(s, p), entorno)
            return
        for p, (opciones, entorno) in self.PARTIDAS.items():
            with self.subTest(partida=p):
                self.como_mame(self.juego.padre, self.CUADROS_PARTIDA, opciones, entorno)
                self.capturas_como_mame(self.juego.padre, self.CUADROS_PARTIDA, 100, opciones, entorno)

    @compuerta(6)
    def test_g6_cada_valor_de_los_interruptores_es_como_en_mame(self):
        """Los del menú de la ventana (interruptores.py), con el set padre."""
        casos = interruptores.partidas(self.juego.id)
        if not casos:
            self.skipTest("%s no tiene interruptores" % self.juego.id)
        self.con_mame()
        opciones, entorno = self.CON_DIPS or next(iter(self.PARTIDAS.values()))
        for p in casos:
            with self.subTest(interruptores=str(p)):
                con = tuple(opciones) + ("--dip", p.dip), dict(entorno, MAME_DIP=p.mame)
                self.como_mame(self.juego.padre, self.CUADROS_DIPS, *con, mudo=True)       # hay modos de prueba que no suenan
                self.capturas_como_mame(self.juego.padre, self.CUADROS_DIPS, 100, *con)

    # -- G7: el juego -----------------------------------------------------------------------------------------------------------------
    def driver(self):
        return self.compilador.programa("test_driver", [os.path.join(AQUI, "test_driver.c")] + self.juego.driver,
                                        incluir=[os.path.join(chasis.RAIZ, "frontal")])

    @compuerta(7)
    def test_g7_el_driver_cumple_el_contrato(self):
        self.correr(exe=self.driver())

    @compuerta(7)
    def test_g7_el_driver_guarda_y_carga_el_estado(self):
        roms = self.roms()
        self.sin_reinicios(self.correr(roms, self.CUADROS_DRIVER, exe=self.driver()))
