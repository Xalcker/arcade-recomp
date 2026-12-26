"""Un programa inventado para el HD6301: cada instrucción con cada modo, con registros y banderas al azar.

    python programa_hd6301.py programa.bin

Son bancos de 8 KB y una zona fija de otros 8 al final, para la segunda CPU de Double Dragon, que es donde lo corre MAME (programa_hd6301.lua).
Esa CPU no tiene bancos: el guion se los pone en C000-DFFF cuando el programa escribe en 81F0.

Cada ficha deja en la pila todos los registros y los carga con RTI, corre la instrucción y apila todo: lo que haya hecho queda en los accesos a la
RAM (la del chip, 0040-013F, y la que comparte, 8000-81FF). También van los códigos que no existen, que esta CPU atiende como una interrupción.
Faltan WAI y SLP, que esperan a una, y 12 y 13, que MAME no trata como inexistentes.

La tabla de códigos y de ciclos está escrita aquí aparte, y la prueba comprueba que hd6301.c tiene la misma.
"""
import random
import sys

BANCO, FIJA = 0x2000, 0xE000
VENTANA = 0xC000
MARCA, FIN, ELIGE = 0x81FE, 0x81FA, 0x81F0
FUERA = {0x12, 0x13, 0x1A, 0x3E}        # las que no se prueban en MAME


def tabla():
    """{código: (nombre, modo, ciclos)}, como en el manual del HD6301."""
    t = {}

    def varias(texto, modo, ciclos=None):
        for x in texto.split():
            partes = x.split(":")
            t[int(partes[0], 16)] = (partes[1], modo, int(partes[2]) if len(partes) > 2 else ciclos)

    varias("01:NOP 04:LSRD 05:ASLD 06:TAP 07:TPA 08:INX 09:DEX 0A:CLV 0B:SEV 0C:CLC 0D:SEC 0E:CLI 0F:SEI 10:SBA 11:CBA 16:TAB 17:TBA 18:XGDX:2 "
           "19:DAA:2 1A:SLP:4 1B:ABA 30:TSX 31:INS 32:PULA:3 33:PULB:3 34:DES 35:TXS 36:PSHA:4 37:PSHB:4 38:PULX:4 39:RTS:5 3A:ABX 3B:RTI:10 "
           "3C:PSHX:5 3D:MUL:7 3E:WAI:9 3F:SWI:12", "INH", 1)
    varias("20:BRA 21:BRN 22:BHI 23:BLS 24:BCC 25:BCS 26:BNE 27:BEQ 28:BVC 29:BVS 2A:BPL 2B:BMI 2C:BGE 2D:BLT 2E:BGT 2F:BLE", "REL", 3)
    for n, nombre in {0: "NEG", 3: "COM", 4: "LSR", 6: "ROR", 7: "ASR", 8: "ASL", 9: "ROL", 0xA: "DEC", 0xC: "INC", 0xD: "TST", 0xF: "CLR"}.items():
        en_memoria = {"TST": 4, "CLR": 5}.get(nombre, 6)
        t.update({0x40 + n: (nombre + "A", "INH", 1), 0x50 + n: (nombre + "B", "INH", 1), 0x60 + n: (nombre, "IDX", en_memoria),
                  0x70 + n: (nombre, "EXT", en_memoria)})
    t.update({0x6E: ("JMP", "IDX", 3), 0x7E: ("JMP", "EXT", 3)})
    for n, nombre in {1: "AIM", 2: "OIM", 5: "EIM", 0xB: "TIM"}.items():
        t.update({0x60 + n: (nombre, "IMM_IDX", 5 if nombre == "TIM" else 7), 0x70 + n: (nombre, "IMM_DIR", 4 if nombre == "TIM" else 6)})
    for base, letra in ((0x80, "A"), (0xC0, "B")):
        for n, nombre in enumerate(("SUB", "CMP", "SBC", None, "AND", "BIT", "LDA", "STA", "EOR", "ADC", "ORA", "ADD")):
            if nombre:
                nombre = nombre[:2] + nombre[2:].replace("A", "") + letra if nombre in ("LDA", "STA") else nombre + letra
                if n != 7:
                    t[base + n] = (nombre, "IMM8", 2)
                t.update({base + 0x10 + n: (nombre, "DIR", 3), base + 0x20 + n: (nombre, "IDX", 4), base + 0x30 + n: (nombre, "EXT", 4)})
    for n, nombre in {0x83: "SUBD", 0x8C: "CPX", 0x8E: "LDS", 0xC3: "ADDD", 0xCC: "LDD", 0xCE: "LDX"}.items():
        t.update({n: (nombre, "IMM16", 3), n + 0x10: (nombre, "DIR", 4), n + 0x20: (nombre, "IDX", 5), n + 0x30: (nombre, "EXT", 5)})
    for n, nombre in {0x8F: "STS", 0xCD: "STD", 0xCF: "STX"}.items():
        t.update({n + 0x10: (nombre, "DIR", 4), n + 0x20: (nombre, "IDX", 5), n + 0x30: (nombre, "EXT", 5)})
    t.update({0x8D: ("BSR", "REL", 5), 0x9D: ("JSR", "DIR", 5), 0xAD: ("JSR", "IDX", 5), 0xBD: ("JSR", "EXT", 6)})
    return t


def hi(v):
    return v >> 8 & 0xFF


def lo(v):
    return v & 0xFF


class Ficha:
    """Deja en la RAM los datos y los registros, los carga con RTI y corre la instrucción."""

    def __init__(self, r, pc):
        self.r, self.pc = r, pc
        self.s = r.randrange(0x0100, 0x0130)
        self.a, self.b, self.cc = r.randrange(256), r.randrange(256), r.randrange(256)
        if r.random() < 0.25:
            self.a, self.b = r.choice(((0, 0), (0, 1), (0x80, 0), (0, 0x80), (0x7F, 0xFF), (0xFF, 0xFF), (0x99, 0x99), (0x80, 0x80), (1, 0)))
        self.x = r.randrange(0x10000)
        self.previo = []                # (dirección, palabra) que hay que dejar en la RAM

    def largo_previo(self):
        return 6 * len(self.previo) + 4 * 6 + 4

    def montar(self, *op):
        sig = self.pc + self.largo_previo()
        # Lo que saca RTI: CC, B, A, X y PC, desde S + 1
        marco = [(self.s, self.cc), (self.s + 2, self.b << 8 | self.a), (self.s + 4, self.x), (self.s + 6, sig)]
        m = bytearray()
        for a, v in self.previo + marco:
            m += bytes((0xCC, hi(v), lo(v), 0xFD, hi(a), lo(a)))        # LDD #v / STD a
        m += bytes((0x8E, hi(self.s), lo(self.s), 0x3B))                # LDS #s / RTI
        assert len(m) == self.largo_previo()
        m += bytes(op)
        m += bytes((0x3C, 0x37, 0x36, 0x07, 0x36, 0xBF, 0x81, 0xE0))    # PSHX / PSHB / PSHA / TPA / PSHA / STS 81E0
        return bytes(m)


def fichas_de(r, op, nombre, modo):
    """Las fichas de un código: funciones de su dirección de carga que dan sus bytes."""
    s = []
    salta = nombre in ("JMP", "JSR")

    def repetir(n, hacer):
        s.extend([hacer] * n)

    def memoria(f, a):
        """El dato que se va a leer: casi siempre uno de los que cambian las banderas."""
        v = f.r.choice((0, 0x7F, 0x80, 0xFF, 0x0100, 0x7FFF, 0x8000, 0xFFFF, None, None, None, None))
        f.previo.append((a, f.r.randrange(0x10000) if v is None else v))

    def pila(f, v):
        """Un valor que LDS puede dejar en S."""
        return f.r.randrange(0x0100, 0x0130) if nombre == "LDS" else v

    if modo in ("DIR", "IMM_DIR"):
        def hacer(pc):
            f = Ficha(r, pc)
            if nombre == "JSR":         # a la RAM, donde está lo que vuelve: INS / INS / JMP a la que sigue
                destino = 0x60
                sig = pc + 6 * 3 + f.largo_previo() + 2
                f.previo = [(destino, 0x3131), (destino + 2, 0x7E00 | hi(sig)), (destino + 4, lo(sig) << 8)]
                return f.montar(op, destino)
            a = r.randrange(0x40, 0xC0)
            memoria(f, a)
            if nombre == "LDS":
                f.previo[-1] = (a, pila(f, 0))
            return f.montar(op, *([r.randrange(256)] if modo == "IMM_DIR" else []), a)
        repetir(8, hacer)
    elif modo in ("IDX", "IMM_IDX", "EXT"):
        def hacer(pc):
            f = Ficha(r, pc)
            n = {"IDX": 2, "IMM_IDX": 3, "EXT": 3}[modo]
            if salta:
                a = pc + f.largo_previo() + n
            else:
                a = r.randrange(0x8000, 0x81D0)
                memoria(f, a)
                if nombre == "LDS":
                    f.previo[-1] = (a, pila(f, 0))
            if modo == "EXT":
                return f.montar(op, hi(a), lo(a))
            o = r.randrange(256)
            f.x = a - o & 0xFFFF
            return f.montar(op, *([r.randrange(256)] if modo == "IMM_IDX" else []), o)
        repetir(8, hacer)
    elif modo == "IMM8":
        repetir(8, lambda pc: Ficha(r, pc).montar(op, r.choice((0, 1, 0x7F, 0x80, 0xFF, r.randrange(256), r.randrange(256)))))
    elif modo == "IMM16":
        def hacer(pc):
            f = Ficha(r, pc)
            v = pila(f, r.choice((0, 0x7FFF, 0x8000, f.x, r.randrange(65536), r.randrange(65536))))
            return f.montar(op, hi(v), lo(v))
        repetir(8, hacer)
    elif modo == "REL":
        repetir(16 if nombre not in ("BRA", "BRN", "BSR") else 4, lambda pc: Ficha(r, pc).montar(op, 2, 0x86, 0x55))     # se salta LDAA #55
        # Hacia atrás: BRA +2 / BRA fuera / la instrucción
        repetir(4, lambda pc: Ficha(r, pc).montar(0x20, 2, 0x20, 2, op, 0xFC))
    elif nombre == "RTS":
        def hacer(pc):
            f = Ficha(r, pc)
            f.previo = [(0, 0)]
            f.previo = [(f.s + 8, pc + f.largo_previo() + 1)]
            return f.montar(op)
        repetir(6, hacer)
    elif nombre == "RTI":
        def hacer(pc):
            f = Ficha(r, pc)
            f.previo = [(0, 0)] * 4
            sig = pc + f.largo_previo() + 1
            f.previo = [(f.s + 7, r.randrange(0x10000)), (f.s + 9, r.randrange(0x10000)), (f.s + 11, r.randrange(0x10000)), (f.s + 13, sig)]
            return f.montar(op)
        repetir(6, hacer)
    elif nombre == "TXS":
        def hacer(pc):
            f = Ficha(r, pc)
            f.x = r.randrange(0x0100, 0x0130)
            return f.montar(op)
        repetir(6, hacer)
    else:
        repetir({"DAA": 96, "MUL": 24, "TAP": 16, "CLI": 16}.get(nombre, 10), lambda pc: Ficha(r, pc).montar(op))
    return s


def programa():
    """(los bancos y la zona fija, cuántas fichas lleva)"""
    r = random.Random("hd6301")
    t = tabla()
    cola = []
    for op in range(256):
        if op in FUERA:
            continue
        nombre, modo, _ = t.get(op, ("?", "INH", 0))
        cola += fichas_de(r, op, nombre, modo)
    r.shuffle(cola)
    trozos, trozo = [], bytearray()
    for hacer in cola:
        b = hacer(VENTANA + len(trozo))
        if len(trozo) + len(b) > BANCO - 8:
            trozos.append(trozo)
            trozo = bytearray()
            b = hacer(VENTANA)
        trozo += b
    trozos.append(trozo)

    fijo = bytearray(r.randrange(256) for _ in range(0x10000 - FIJA))

    def en_fijo(a, *b):
        fijo[a - FIJA:a - FIJA + len(b)] = bytes(x & 0xFF for x in b)

    elige, atiende, trampa = FIJA + 0x100, FIJA + 0x20, FIJA + 0x30
    # LDS #0130 / LDX #0 / LDAA #1 / STAA marca / JMP elige
    en_fijo(FIJA, 0x8E, 0x01, 0x30, 0xCE, 0, 0, 0x86, 1, 0xB7, hi(MARCA), lo(MARCA), 0x7E, hi(elige), lo(elige))
    en_fijo(atiende, 0x3B)
    en_fijo(trampa, 0x30, 0xEC, 5, 0xC3, 0, 1, 0xED, 5, 0x3B)           # TSX / LDD 5,X / ADDD #1 / STD 5,X / RTI: se salta el código
    for i, b in enumerate(trozos):
        sig = elige + 8 * (i + 1)
        b += bytes((0x7E, hi(sig), lo(sig)))
        b += bytes(r.randrange(256) for _ in range(BANCO - len(b)))
        en_fijo(elige + 8 * i, 0x86, i, 0xB7, hi(ELIGE), lo(ELIGE), 0x7E, hi(VENTANA), lo(VENTANA))
    en_fijo(elige + 8 * len(trozos), 0xB7, hi(FIN), lo(FIN), 0x20, 0xFE)        # la marca del fin y a dar vueltas
    for v, a in {0xFFEE: trampa, 0xFFF8: atiende, 0xFFFA: atiende, 0xFFFC: atiende, 0xFFFE: FIJA}.items():
        en_fijo(v, hi(a), lo(a))
    return b"".join(bytes(b) for b in trozos) + bytes(fijo), len(cola)


if __name__ == "__main__":
    imagen, fichas = programa()
    with open(sys.argv[1], "wb") as f:
        f.write(imagen)
    print("%d fichas en %d bancos" % (fichas, len(imagen) // BANCO - 1))
