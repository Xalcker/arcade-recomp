"""Programas inventados para el 6809: cada instrucción con cada modo, con registros y banderas al azar.

    python programa_m6809.py principal|sonido PARTE programa.bin

Cada parte es un programa de 8 bancos de 16 KB y una zona fija al final, para una de las dos CPU de Double Dragon, que es donde los corre MAME
(programa_m6809.lua): la principal, un HD6309E, ve el banco en 4000-7FFF y lo elige en 3808; la de sonido, un MC6809, no tiene bancos, y el
guion se los pone en 8000-BFFF cuando escribe en 0FF0. Entre todas las partes están todas las fichas.

Cada ficha pone la memoria y los registros, escribe la marca (0FFE), pone las banderas, corre la instrucción y apila todo: lo que haya hecho
queda en los accesos a la RAM (0000-0FFF). En la principal la línea FIRQ está siempre puesta, y en la de sonido la IRQ: así, una instrucción que abre
su máscara entra en la interrupción justo después.

La tabla de códigos está escrita aquí aparte, y la prueba comprueba que m6809_tabla.h tiene los mismos.
"""
import random
import sys

PARTES = 3
BANCOS, BANCO = 8, 0x4000
MARCA, FIN, ELIGE = 0x0FFE, 0x0FFA, 0x0FF0
RAM0, RAM1 = 0x0100, 0x0B00
X, Y, U, S, PC = 0, 1, 2, 3, 4      # los cuatro primeros, como van en el byte del modo indexado

# De cada CPU: dónde ve el banco, dónde empieza su zona fija, y cómo elige el banco n
MAQUINAS = {
    "principal": dict(ventana=0x4000, fija=0x8000, elige=0x3808, valor=lambda n: n << 5, con_nmi=True),
    "sonido": dict(ventana=0x8000, fija=0xC000, elige=ELIGE, valor=lambda n: n, con_nmi=False),
}


def tabla():
    """{código: (nombre, modo)}. Los del prefijo 10 van desde 0x100 y los del prefijo 11, desde 0x200."""
    t = {}
    for n, nombre in {0: "NEG", 3: "COM", 4: "LSR", 6: "ROR", 7: "ASR", 8: "ASL", 9: "ROL", 0xA: "DEC", 0xC: "INC", 0xD: "TST", 0xF: "CLR"}.items():
        t.update({n: (nombre, "DIR"), n + 0x40: (nombre + "A", "INH"), n + 0x50: (nombre + "B", "INH"), n + 0x60: (nombre, "IDX"),
                  n + 0x70: (nombre, "EXT")})

    def modos(n, nombre, inmediato):
        if inmediato:
            t[n] = (nombre, inmediato)
        t.update({n + 0x10: (nombre, "DIR"), n + 0x20: (nombre, "IDX"), n + 0x30: (nombre, "EXT")})

    for base, letra in ((0x80, "A"), (0xC0, "B")):
        for n, nombre in enumerate(("SUB", "CMP", "SBC", None, "AND", "BIT", "LD", "ST", "EOR", "ADC", "OR", "ADD")):
            if nombre:
                modos(base + n, nombre + letra, None if nombre == "ST" else "IMM8")
    for n, nombre in {0x83: "SUBD", 0xC3: "ADDD", 0x8C: "CMPX", 0x18C: "CMPY", 0x183: "CMPD", 0x283: "CMPU", 0x28C: "CMPS", 0x8E: "LDX",
                      0x18E: "LDY", 0xCC: "LDD", 0xCE: "LDU", 0x1CE: "LDS"}.items():
        modos(n, nombre, "IMM16")
    for n, nombre in {0x8F: "STX", 0x18F: "STY", 0xCD: "STD", 0xCF: "STU", 0x1CF: "STS", 0x8D: "JSR"}.items():
        modos(n, nombre, None)
    t.update({0x0E: ("JMP", "DIR"), 0x6E: ("JMP", "IDX"), 0x7E: ("JMP", "EXT")})
    for n, si in enumerate(("RA", "RN", "HI", "LS", "CC", "CS", "NE", "EQ", "VC", "VS", "PL", "MI", "GE", "LT", "GT", "LE")):
        t[0x20 + n] = ("B" + si, "REL8")
        t[0x120 + n] = ("LB" + si, "REL16")
    t.update({0x16: ("LBRA", "REL16"), 0x17: ("LBSR", "REL16"), 0x8D: ("BSR", "REL8")})
    for n, nombre in {0x12: "NOP", 0x13: "SYNC", 0x19: "DAA", 0x1D: "SEX", 0x39: "RTS", 0x3A: "ABX", 0x3B: "RTI", 0x3D: "MUL", 0x3F: "SWI",
                      0x13F: "SWI2", 0x23F: "SWI3"}.items():
        t[n] = (nombre, "INH")
    for n, nombre in {0x1A: "ORCC", 0x1C: "ANDCC", 0x3C: "CWAI"}.items():
        t[n] = (nombre, "IMM8")
    for n, nombre in {0x1E: "EXG", 0x1F: "TFR", 0x34: "PSHS", 0x35: "PULS", 0x36: "PSHU", 0x37: "PULU"}.items():
        t[n] = (nombre, "PB")
    for n, nombre in enumerate(("LEAX", "LEAY", "LEAS", "LEAU")):
        t[0x30 + n] = (nombre, "IDX")
    return t


def hi(v):
    return v >> 8 & 0xFF


def lo(v):
    return v & 0xFF


def codigo(op):
    """Los bytes del código de operación, con su prefijo."""
    return [op] if op < 0x100 else [0x0F + (op >> 8), op & 0xFF]


class Ficha:
    def __init__(self, r, pc):
        self.r, self.pc, self.m = r, pc, bytearray()
        self.reg = {X: r.randrange(0x10000), Y: r.randrange(0x10000), U: r.randrange(0x10000), S: r.randrange(0x0C80, 0x0F00)}
        self.d = r.randrange(0x10000)
        if r.random() < 0.25:
            self.d = r.choice((0, 1, 0x80, 0x8000, 0xFF, 0x7F, 0x7FFF, 0xFFFF, 0x0100, 0x00FF, 0x0F0F, 0x9999, 0x8080, 0x8001))
        self.cc = r.randrange(256) | 0x50
        self.dp = r.randrange(256)
        self.previo = []            # (dirección, palabra) que hay que dejar en la RAM
        self.datos = b""            # lo que va detrás, que la ficha se salta

    def e(self, *b):
        self.m.extend(x & 0xFF for x in b)

    def montar(self, op):
        """Lo de antes, la instrucción y la foto."""
        for a, v in self.previo:
            self.e(0xCC, hi(v), lo(v), 0xFD, hi(a), lo(a))                  # LDD #v / STD a
        self.e(0x10, 0xCE, hi(self.reg[S]), lo(self.reg[S]))
        self.e(0x8E, hi(self.reg[X]), lo(self.reg[X]))
        self.e(0x10, 0x8E, hi(self.reg[Y]), lo(self.reg[Y]))
        self.e(0xCE, hi(self.reg[U]), lo(self.reg[U]))
        self.e(0x86, self.dp, 0x1F, 0x8B)                                   # LDA #dp / TFR A,DP
        self.e(0xCC, hi(self.d), lo(self.d))
        self.e(0xB7, hi(MARCA), lo(MARCA))                                  # STA marca
        self.e(0x1C, 0x50, 0x1A, self.cc)                                   # ANDCC / ORCC
        assert len(self.m) == self.largo_previo()
        self.e(*op)
        self.e(0x34, 0xFF)                                                  # PSHS todo
        if self.datos:
            self.e(0x20, len(self.datos), *self.datos)                      # BRA al final
        return bytes(self.m)

    def largo_previo(self):
        return 6 * len(self.previo) + 28


def signo8(v):
    return v - 256 if v & 0x80 else v


def postbytes(r):
    """(byte, forma, registro, indirecto) de todos los modos válidos. El desplazamiento de 5 bits se pone después."""
    s = []
    for reg in (X, Y, U, S):
        s.append((reg << 5, "DESP5", reg, 0))
        for ind in (0, 1):
            for k, n in {0: "POSINC1", 1: "POSINC2", 2: "PREDEC1", 3: "PREDEC2", 4: "CERO", 5: "CON_B", 6: "CON_A", 8: "DESP8", 9: "DESP16",
                         11: "CON_D"}.items():
                if not (ind and k in (0, 2)):
                    s.append((0x80 | reg << 5 | ind << 4 | k, n, reg, ind))
    for ind in (0, 1):
        s.append((0x8C | ind << 4 | r.randrange(4) << 5, "DESP8", PC, ind))
        s.append((0x8D | ind << 4 | r.randrange(4) << 5, "DESP16", PC, ind))
    s.append((0x9F, "CORCHETES", None, 1))
    return s


def indexada(r, pc, op, pb, forma, reg, ind, salta=False, dato=None):
    """Una ficha con el modo indexado, cuya dirección efectiva está en la RAM; la de un salto es la de la instrucción que sigue."""
    f = Ficha(r, pc)
    cuantos = {"CORCHETES": 2, "DESP16": 2, "DESP8": 1}.get(forma, 0)
    n = len(codigo(op)) + 1 + cuantos
    ea = r.randrange(RAM0, RAM1)
    base = r.choice([a for a in (ea - 0x40, ea + 0x40, ea + 0x33)]) if ind else ea      # la dirección antes de la indirección
    if dato is not None:
        f.previo.append((ea, dato))
    if ind and not (forma == "DESP8" and reg == PC):
        f.previo.append((base, ea))
    sig = pc + f.largo_previo() + n
    if salta:
        ea = sig
        if not ind:
            base = ea
        elif f.previo:
            f.previo[-1] = (base, ea)
    if forma == "CORCHETES":
        return f, codigo(op) + [pb, hi(base), lo(base)]
    if reg == PC:
        if forma == "DESP16":
            o = base - sig
        elif ind:                       # la dirección, detrás de la ficha: PSHS, BRA y ella
            f.datos = bytes((hi(ea), lo(ea)))
            o = 4
        else:
            o = 0 if salta else r.randrange(-128, 128)
        return f, codigo(op) + [pb] + ([hi(o), lo(o)] if forma == "DESP16" else [lo(o)])
    extra = []
    if forma == "DESP5":
        o = r.randrange(-16, 16)
        pb |= o & 0x1F
    elif forma == "DESP8":
        o = r.randrange(-128, 128)
        extra = [lo(o)]
    elif forma == "DESP16":
        o = r.randrange(-0x8000, 0x8000)
        extra = [hi(o), lo(o)]
    else:
        o = {"CON_A": signo8(hi(f.d)), "CON_B": signo8(lo(f.d)), "CON_D": f.d, "PREDEC1": -1, "PREDEC2": -2}.get(forma, 0)
    f.reg[reg] = base - o & 0xFFFF
    return f, codigo(op) + [pb] + extra


def fichas_de(r, op, nombre, modo):
    """Las fichas de un código: funciones de su dirección de carga que dan sus bytes, o None si esa no se puede hacer."""
    s = []

    def simple(datos, preparar=None):
        def hacer(pc):
            f = Ficha(r, pc)
            if preparar:
                preparar(f)
            return f.montar(codigo(op) + datos)
        s.append(hacer)

    salta = nombre in ("JMP", "JSR")
    # LDS, que apile en la RAM
    memoria = (lambda: r.randrange(0x0C80, 0x0F00)) if nombre == "LDS" else (lambda: r.choice((0, 0x7F, 0x80, 0xFF, 0x7FFF, 0x8000, 0xFFFF) + (None,) * 5))
    if modo == "IDX":
        for pb, forma, reg, ind in postbytes(r):
            def hacer(pc, pb=pb, forma=forma, reg=reg, ind=ind):
                f, b = indexada(r, pc, op, pb, forma, reg, ind, salta, memoria())
                return f.montar(b)
            s.append(hacer)
    elif modo in ("DIR", "EXT"):
        for _ in range(5):
            def hacer(pc):
                f = Ficha(r, pc)
                ea, dato = r.randrange(RAM0, RAM1), memoria()
                if dato is not None:
                    f.previo.append((ea, dato))
                if salta:
                    ea = pc + f.largo_previo() + len(codigo(op)) + (1 if modo == "DIR" else 2)
                if modo == "DIR":
                    f.dp = hi(ea)
                return f.montar(codigo(op) + ([lo(ea)] if modo == "DIR" else [hi(ea), lo(ea)]))
            s.append(hacer)
    elif modo == "IMM8":
        for _ in range(24 if nombre in ("ANDCC", "ORCC") else 12 if nombre == "CWAI" else 6):
            v = r.randrange(256) if nombre in ("ANDCC", "ORCC") else r.choice((0, 0x7F, 0x80, 0xFF, r.randrange(256), r.randrange(256)))
            simple([v & ~0x50 if nombre == "CWAI" else v])
    elif modo == "IMM16":
        for _ in range(6):
            v = r.randrange(0x0C80, 0x0F00) if nombre == "LDS" else r.choice((0, 0x7FFF, 0x8000, r.randrange(65536), r.randrange(65536)))
            simple([hi(v), lo(v)])
    elif modo in ("REL8", "REL16"):
        n = len(codigo(op)) + (1 if modo == "REL8" else 2)
        for k in range(24 if nombre[-2:] not in ("RA", "RN", "SR") else 6):
            simple(([2] if modo == "REL8" else [0, 2]) + [0x86, 0x55])      # se salta LDA #55
        for k in range(6):                                                  # hacia atrás: BRA +2 / BRA fuera / la instrucción
            def hacer(pc):
                return Ficha(r, pc).montar([0x20, 2, 0x20, n] + codigo(op) + ([lo(-2 - n)] if modo == "REL8" else [0xFF, lo(-2 - n)]))
            s.append(hacer)
    elif nombre in ("PSHS", "PSHU"):
        for n in [1 << b for b in range(8)] + [0, 0xFF] + [r.randrange(256) for _ in range(20)]:
            def poner(f):
                if nombre == "PSHU":
                    f.reg[U] = r.randrange(RAM0, RAM1)
            simple([n], poner)
    elif nombre in ("PULS", "PULU"):
        for n in [1 << b for b in range(8)] + [0, 0xFF] + [r.randrange(256) for _ in range(20)]:
            def hacer(pc, n=n):
                f = Ficha(r, pc)
                base = f.reg[S if nombre == "PULS" else U] = r.randrange(0x0400, RAM1)
                f.previo = [(0, 0)] * 7
                sig = pc + f.largo_previo() + 2
                b = bytearray(r.randrange(256) for _ in range(14))
                k = 0
                for bit in range(8):
                    if not n >> bit & 1:
                        continue
                    if bit == 7:
                        b[k:k + 2] = bytes((hi(sig), lo(sig)))
                    if bit == 6 and nombre == "PULU":           # S: que siga en la RAM
                        b[k:k + 2] = bytes((0x0E, r.randrange(256)))
                    k += 1 if bit < 4 else 2
                f.previo = [(base + 2 * i, b[2 * i] << 8 | b[2 * i + 1]) for i in range(7)]
                return f.montar(codigo(op) + [n])
            s.append(hacer)
    elif modo == "PB":                                          # EXG y TFR: 0 = D, 1-4 = X, Y, U y S, 5 = PC, 8-11 = A, B, CC y DP
        registros = (0, 1, 2, 3, 4, 5, 8, 9, 10, 11)
        for n in [a << 4 | b for a in registros for b in registros]:
            def hacer(pc, n=n):
                f = Ficha(r, pc)
                sig = pc + f.largo_previo() + 2
                origen, destino = n >> 4, n & 15

                def valor(reg, v):
                    if reg == 0:
                        f.d = v
                    elif reg < 5:
                        f.reg[reg - 1] = v
                    elif reg in (8, 9):
                        f.d = lo(v) * 0x101
                    elif reg == 11:
                        f.dp = lo(v)

                pares = [(origen, destino)] + ([(destino, origen)] if nombre == "EXG" else [])
                for de, a in pares:
                    if a == 5 and de > 5:
                        return None                             # el PC, de uno de 8 bits: no se sabe a dónde iría
                    if a == 5:
                        valor(de, sig)
                    elif a == 4 and 5 not in (de, destino, origen) and de != 4:
                        valor(de, 0x0E0E)
                if {origen, destino} == {4, 10}:
                    f.reg[S] = 0x0E50 | r.randrange(256)        # a CC, con las interrupciones cerradas
                return f.montar(codigo(op) + [n])
            s.append(hacer)
    elif nombre == "RTS":
        for _ in range(6):
            def hacer(pc):
                f = Ficha(r, pc)
                f.previo = [(0, 0)]
                f.previo = [(f.reg[S], pc + f.largo_previo() + 1)]
                return f.montar(codigo(op))
            s.append(hacer)
    elif nombre == "RTI":
        for k in range(24):
            def hacer(pc, e=k & 1):
                f = Ficha(r, pc)
                f.previo = [(0, 0)] * 6
                sig = pc + f.largo_previo() + 1
                b = bytearray(r.randrange(256) for _ in range(12))
                b[0] = b[0] & 0x7F | e << 7
                b[10 if e else 1:12 if e else 3] = bytes((hi(sig), lo(sig)))
                f.previo = [(f.reg[S] + 2 * i, b[2 * i] << 8 | b[2 * i + 1]) for i in range(6)]
                return f.montar(codigo(op))
            s.append(hacer)
    else:
        for _ in range(96 if nombre == "DAA" else 6 if nombre in ("NOP", "SYNC", "SWI", "SWI2", "SWI3") else 24):
            simple([])
    return s


def programa(maquina, parte):
    """(los bancos y la zona fija, cuántas fichas lleva)"""
    m = MAQUINAS[maquina]
    ventana, fija = m["ventana"], m["fija"]
    r = random.Random("%s %d" % (maquina, parte))
    cola = []
    for op, (nombre, modo) in sorted(tabla().items()):
        if op == 0x120 and maquina == "principal":
            continue                                    # LBRA con el prefijo 10: el HD6309 no la tiene
        cola += fichas_de(r, op, nombre, modo)
    cola = cola[parte::PARTES]
    r.shuffle(cola)
    fijo = bytearray(r.randrange(256) for _ in range(0x10000 - fija))

    def en_fijo(a, *b):
        fijo[a - fija:a - fija + len(b)] = bytes(x & 0xFF for x in b)

    trozos, trozo, hechas = [], bytearray(), 0
    for hacer in cola:
        b = hacer(ventana + len(trozo))
        if b is None:
            continue
        if len(trozo) + len(b) > BANCO - 16:
            trozos.append(trozo)
            trozo = bytearray()
            b = hacer(ventana)
        trozo += b
        hechas += 1
    trozos.append(trozo)
    assert len(trozos) <= BANCOS, "no cabe: hacen falta %d bancos" % len(trozos)

    # El arranque. En la principal, la NMI no se puede cerrar: se espera la primera, que llega con el blanco vertical, y como nadie la
    # reconoce ya no hay otra
    empieza, elige, atiende, atiende_swi = fija + 0x10, fija + 0x100, fija + 0x20, fija + 0x30
    en_fijo(fija, 0x10, 0xCE, 0x0F, 0x00, *((0x20, 0xFE) if m["con_nmi"] else (0x7E, hi(empieza), lo(empieza))))    # LDS / BRA *
    en_fijo(empieza, 0x10, 0xCE, 0x0F, 0x00, 0x7E, hi(elige), lo(elige))
    en_fijo(atiende, 0xA6, 0xE4, 0x8A, 0x50, 0xA7, 0xE4, 0x3B)              # LDA ,S / ORA #50 / STA ,S / RTI: vuelve con las dos cerradas
    en_fijo(atiende_swi, 0x34, 0xFF, 0x32, 0x6C, 0x3B)                      # PSHS todo / LEAS 12,S / RTI
    for i, t in enumerate(trozos):
        sig = elige + 8 * (i + 1)
        t += bytes((0x7E, hi(sig), lo(sig)))
        t += bytes(r.randrange(256) for _ in range(BANCO - len(t)))
        en_fijo(elige + 8 * i, 0x86, m["valor"](i), 0xB7, hi(m["elige"]), lo(m["elige"]), 0x7E, hi(ventana), lo(ventana))
    en_fijo(elige + 8 * len(trozos), 0xB7, hi(FIN), lo(FIN), 0x20, 0xFE)    # la marca del fin y a dar vueltas
    for v, a in {0xFFF2: atiende_swi, 0xFFF4: atiende_swi, 0xFFF6: atiende, 0xFFF8: atiende, 0xFFFA: atiende_swi, 0xFFFC: empieza, 0xFFFE: fija}.items():
        en_fijo(v, hi(a), lo(a))
    trozos += [bytes(BANCO)] * (BANCOS - len(trozos))
    return b"".join(bytes(t) for t in trozos) + bytes(fijo), hechas


if __name__ == "__main__":
    imagen, fichas = programa(sys.argv[1], int(sys.argv[2]))
    with open(sys.argv[3], "wb") as f:
        f.write(imagen)
    print("%d fichas" % fichas)
