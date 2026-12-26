"""Un programa inventado para la CPU Konami: cada instrucción de konami_tabla.h con cada modo, con registros y banderas al azar.

    python programa_konami.py SEMILLA programa.bin

programa.bin son los 512 KB del programa de The Simpsons, que es donde lo corre MAME (programa_konami.lua). Cada ficha pone la memoria y los
registros, escribe la marca (5FFE), pone las banderas, corre la instrucción y apila todo: lo que haya hecho queda en los accesos a la RAM.
"""
import os
import random
import re
import sys

TABLA = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "konami_tabla.h")
MARCA, FIN = 0x5FFE, 0x5FFA
RAM0, RAM1 = 0x4100, 0x5B00
X, Y, U, S, PC = 2, 3, 5, 6, 7      # como van en el postbyte del modo indexado


def tabla():
    """[(nombre, modo)] de los 256 códigos; los que no existen, con el modo None."""
    with open(TABLA, encoding="utf-8") as f:
        filas = {int(c, 16): (n, m) for c, n, m in re.findall(r'OP\(0x([0-9A-F]{2}), "(\w+)", (\w+),', f.read())}
    return [filas.get(c, ("???", None)) for c in range(256)]


def hi(v):
    return v >> 8 & 0xFF


def lo(v):
    return v & 0xFF


class Ficha:
    def __init__(self, r, pc):
        self.r, self.pc, self.m = r, pc, bytearray()
        self.reg = {X: r.randrange(0x10000), Y: r.randrange(0x10000), U: r.randrange(0x10000), S: r.randrange(0x5C80, 0x5F00)}
        self.d = r.randrange(0x10000)
        if r.random() < 0.25:
            self.d = r.choice((0, 1, 0x80, 0x8000, 0xFF, 0x7F, 0x7FFF, 0xFFFF, 0x0100, 0x00FF, 0x0F0F, 0x9999, 0x8080, 0x0001, 0x8001))
        self.cc = r.randrange(256) | 0x50
        self.dp = None
        self.previo = []            # (dirección, palabra) que hay que dejar en la RAM

    def e(self, *b):
        self.m.extend(x & 0xFF for x in b)

    def montar(self, op):
        """Lo de antes, la instrucción (op: función que da sus bytes sabiendo su dirección) y la foto."""
        for a, v in self.previo:
            self.e(0x40, hi(v), lo(v), 0x58, 0x07, hi(a), lo(a))            # LDD #v / STD a
        if self.dp is not None:
            self.e(0x40, self.dp, 0, 0x58, 0x07, 0x5F, 0xF0)                # LDD #dp:00 / STD 5FF0
            self.e(0x46, 0x5F, 0xF0, 0x0F, 0x08)                            # LDU #5FF0 / PULU DP
        self.e(0x48, hi(self.reg[S]), lo(self.reg[S]))
        self.e(0x42, hi(self.reg[X]), lo(self.reg[X]))
        self.e(0x44, hi(self.reg[Y]), lo(self.reg[Y]))
        self.e(0x46, hi(self.reg[U]), lo(self.reg[U]))
        self.e(0x40, hi(self.d), lo(self.d))
        self.e(0x3A, 0x07, hi(MARCA), lo(MARCA))                            # STA marca
        self.e(0x3C, 0x50, 0x3D, self.cc)                                   # ANDCC / ORCC
        self.e(*op)
        self.e(0x0C, 0xFF)                                                  # PSHS todo
        return bytes(self.m)

    def largo_previo(self):
        return 7 * len(self.previo) + (12 if self.dp is not None else 0) + 15 + 4 + 4


def signo8(v):
    return v - 256 if v & 0x80 else v


def signo16(v):
    return v - 65536 if v & 0x8000 else v


def postbytes():
    """(postbyte, clase, registro, indirecto) de todos los modos válidos."""
    s = []
    for ind in (0, 1):
        s.append((0x07 | ind << 3, "EXT", 0, ind))
        s.append((0xC4 | ind << 3, "DIRECT", 0, ind))
        for reg in (X, Y, U, S, PC):
            for k, n in enumerate(("POSTINC1", "POSTINC2", "PREDEC1", "PREDEC2", "OFF8", "OFF16", "ZERO")):
                if reg == PC and k < 4:
                    continue
                s.append((reg << 4 | ind << 3 | k, n, reg, ind))
            for k, n in ((0, "ACCA"), (1, "ACCB"), (7, "ACCD")):
                s.append((0x80 | reg << 4 | ind << 3 | k, n, reg, ind))
    return s


def indexada(r, pc, op, pb, clase, reg, ind, destino=None, fila=None, dato=None):
    """Una ficha con modo indexado cuya dirección efectiva es `destino` (función de la dirección que sigue) o una al azar de la RAM."""
    for intento in range(200):
        f = Ficha(r, pc)
        ea = r.randrange(RAM0, RAM1)
        n_extra = {"EXT": 2, "OFF16": 2, "OFF8": 1, "DIRECT": 1}.get(clase, 0)
        if dato is not None:
            f.previo.append((ea, dato))
        base = r.randrange(RAM0, RAM1) if ind else ea           # la dirección antes de la indirección
        if ind:
            if abs(base - ea) < 4:
                continue
            f.previo.append((base, ea))
        if clase == "DIRECT":
            f.dp = hi(base)
        ini = pc + f.largo_previo()
        sig = ini + 2 + n_extra
        if destino is not None:
            ea2 = destino(sig)
            if ind:
                f.previo[-1] = (base, ea2)
            else:
                base = ea2
                if clase == "DIRECT":
                    f.dp = hi(base)
            if dato is not None:
                return None
        extra = []
        pcbase = ini + 2
        if clase == "EXT":
            extra = [hi(base), lo(base)]
        elif clase == "DIRECT":
            extra = [lo(base)]
        elif clase == "OFF16":
            if reg == PC:
                o = base - pcbase
            else:
                o = r.randrange(-0x3000, 0x3000)
                f.reg[reg] = base - o & 0xFFFF
            extra = [hi(o & 0xFFFF), lo(o)]
        elif clase == "OFF8":
            if reg == PC:
                if ind:
                    return None
                o = r.randrange(-128, 128)
                if destino is not None:
                    o = base - pcbase
                    if not -128 <= o < 128:
                        return None
            else:
                o = r.randrange(-128, 128)
                f.reg[reg] = base - o & 0xFFFF
            extra = [o & 0xFF]
        elif clase == "ZERO":
            if reg == PC:
                if ind or destino is not None:
                    return None
            else:
                f.reg[reg] = base
        elif clase.startswith("POST"):
            f.reg[reg] = base
        elif clase.startswith("PRE"):
            f.reg[reg] = base + int(clase[-1])
        else:
            if reg == PC:
                if clase != "ACCD":
                    if ind or destino is not None:
                        return None
                else:
                    f.d = base - pcbase & 0xFFFF
            else:
                o = {"ACCA": signo8(hi(f.d)), "ACCB": signo8(lo(f.d)), "ACCD": signo16(f.d)}[clase]
                f.reg[reg] = base - o & 0xFFFF
        if reg != S and not 0x4000 <= f.reg[S] < 0x6000:
            continue
        if fila == "LEAS" and not 0x4100 <= ea < 0x5F00:
            continue
        if reg == S and not 0x4020 <= f.reg[S] < 0x5FE0:
            if intento < 199:
                continue
            return None
        return f, [op, pb] + extra
    return None


def fichas_de(r, op, fila, pcs):
    """Las fichas de un código: funciones de su dirección de carga que dan (bytes, qué es) o None."""
    nombre, modo = fila
    s = []

    def simple(datos, preparar=None, **que):
        def hacer(pc):
            f = Ficha(r, pc)
            d = datos(f) if callable(datos) else datos
            if preparar:
                preparar(f)
            return f.montar([op] + d), dict(op=op, nombre=nombre, **que)
        s.append(hacer)

    if modo == "IDX":
        salto = nombre in ("JMP", "JSR")
        for pb, clase, reg, ind in postbytes():
            for _ in range(1):
                def hacer(pc, pb=pb, clase=clase, reg=reg, ind=ind):
                    dato = None
                    if nombre == "SETLN":
                        if reg == PC and not (clase in ("OFF16", "ACCD")):
                            return None
                        dato = (pcs["banco"] | r.randrange(4) << 6) << 8 | r.randrange(256)
                    elif nombre == "LDS":
                        dato = r.randrange(0x4100, 0x5F00)      # que apile en la RAM
                    x = indexada(r, pc, op, pb, clase, reg, ind, (lambda sig: sig) if salto else None, nombre, dato)
                    if x is None:
                        return None
                    f, b = x
                    return f.montar(b), dict(op=op, nombre=nombre, pb=pb, clase=clase, reg=reg, ind=ind, a=hi(f.d))
                s.append(hacer)
    elif modo == "IMM8":
        for _ in range(6):
            if nombre == "SETLN":
                simple(lambda f: [pcs["banco"] | r.randrange(4) << 6])
            elif nombre == "ANDCC":
                simple([r.randrange(256) | 0x50])
            elif nombre == "ORCC":
                simple([r.randrange(256)])
            else:
                simple([r.choice((0, 0x7F, 0x80, 0xFF, r.randrange(256), r.randrange(256)))])
    elif modo == "IMM16":
        for _ in range(6):
            if nombre == "LDS":
                v = r.randrange(0x4100, 0x5F00)
            else:
                v = r.choice((0, 0x7FFF, 0x8000, r.randrange(65536), r.randrange(65536), r.randrange(65536)))
            simple([hi(v), lo(v)])
    elif modo == "CNT":
        for n in list(range(0, 18)) + [31, 32, 33, 128, 255]:
            simple([n], cnt=n)
    elif modo in ("REL8", "REL16"):
        for _ in range(24):
            o = [2] if modo == "REL8" else [0, 2]
            if nombre in ("DBJNZ", "DXJNZ") and r.random() < 0.4:
                uno = r.choice((0, 1))

                def poner(f, uno=uno):
                    f.d = f.d & 0xFF00 | uno
                    f.reg[X] = uno
                simple(o + [0x10, 0x55], poner)         # salta LDA #55
            else:
                simple(o + [0x10, 0x55])
    elif modo == "PB" and nombre in ("PSHS", "PSHU"):
        for n in [1 << b for b in range(8)] + [0, 0xFF] + [r.randrange(256) for _ in range(20)]:
            def poner(f):
                if nombre == "PSHU":
                    f.reg[U] = r.randrange(0x4100, 0x5B00)
            simple([n], poner, pb=n)
    elif modo == "PB" and nombre in ("PULS", "PULU"):
        for n in [1 << b for b in range(8)] + [0, 0xFF] + [r.randrange(256) for _ in range(20)]:
            def hacer(pc, n=n):
                f = Ficha(r, pc)
                p = S if nombre == "PULS" else U
                base = r.randrange(0x5000, 0x5B00)
                f.reg[p] = base
                cuantas = 7
                f.previo = [(base + 2 * i, 0) for i in range(cuantas)]
                sig = pc + f.largo_previo() + 2
                b = bytearray(r.randrange(256) for _ in range(2 * cuantas))
                k = 0
                for bit in range(8):
                    if not n >> bit & 1:
                        continue
                    if bit == 0:
                        b[k] |= 0x50
                    if bit == 7:
                        b[k:k + 2] = bytes((hi(sig), lo(sig)))
                    if bit == 6 and nombre == "PULU":           # S: que siga en la RAM
                        b[k:k + 2] = bytes((0x5E, r.randrange(256)))
                    k += 1 if bit < 4 else 2
                f.previo = [(base + 2 * i, b[2 * i] << 8 | b[2 * i + 1]) for i in range(cuantas)]
                return f.montar([op, n]), dict(op=op, nombre=nombre, pb=n)
            s.append(hacer)
    elif modo == "PB":                                          # EXG y TFR
        for n in range(256):
            def hacer(pc, n=n):
                f = Ficha(r, pc)
                r1, r2 = n & 7, n >> 4 & 7
                sig = pc + f.largo_previo() + 2
                tfr = n & 0x80
                if tfr:
                    dest, orig = [r2], r1
                    if PC in dest:
                        if orig in (X, Y, U):
                            f.reg[orig] = sig
                        elif orig == 1:
                            f.d = sig
                        elif orig != PC:
                            return None
                    if S in dest:
                        if orig in (X, Y, U):
                            f.reg[orig] = 0x5E00
                        elif orig == 1:
                            f.d = 0x5E00
                        elif orig != S:
                            return None
                else:
                    if r1 != r2 and PC in (r1, r2):
                        otro = r1 if r2 == PC else r2
                        if otro in (X, Y, U):
                            f.reg[otro] = sig
                        elif otro == 1:
                            f.d = sig
                        else:
                            return None
                    if r1 != r2 and S in (r1, r2) and PC not in (r1, r2):
                        otro = r1 if r2 == S else r2
                        if otro in (X, Y, U):
                            f.reg[otro] = 0x5E00
                        elif otro == 1:
                            f.d = 0x5E00
                        else:
                            return None
                return f.montar([op, n]), dict(op=op, nombre=nombre, pb=n)
            s.append(hacer)
    elif nombre == "RTS":
        for _ in range(4):
            def hacer(pc):
                f = Ficha(r, pc)
                f.reg[S] = r.randrange(0x5000, 0x5B00)
                f.previo = [(f.reg[S], 0)]
                f.previo = [(f.reg[S], pc + f.largo_previo() + 1)]
                return f.montar([op]), dict(op=op, nombre=nombre)
            s.append(hacer)
    elif nombre == "RTI":
        for k in range(12):
            def hacer(pc, k=k):
                f = Ficha(r, pc)
                base = f.reg[S] = r.randrange(0x5000, 0x5B00)
                f.previo = [(base + 2 * i, 0) for i in range(6)]
                sig = pc + f.largo_previo() + 1
                b = bytearray(r.randrange(256) for _ in range(12))
                b[0] = r.randrange(128) | 0x50 | (0x80 if k & 1 else 0)
                b[10 if k & 1 else 1:12 if k & 1 else 3] = bytes((hi(sig), lo(sig)))
                f.previo = [(base + 2 * i, b[2 * i] << 8 | b[2 * i + 1]) for i in range(6)]
                return f.montar([op]), dict(op=op, nombre=nombre, e=k & 1)
            s.append(hacer)
    elif nombre in ("BMOVE", "MOVE", "BSET", "BSETW"):
        for k in range(16):
            def poner(f, k=k):
                f.reg[X] = r.randrange(0x4100, 0x4F00)
                f.reg[Y] = r.randrange(0x5000, 0x5A00)
                f.reg[U] = k if k < 10 else r.randrange(10, 60)
            simple([], poner)
    else:
        for _ in range(24):
            def poner(f):
                if nombre == "DIVX" and r.random() < 0.3:
                    f.d &= 0xFF00
                if r.random() < 0.2:
                    f.reg[X] = r.choice((0, 1, 0xFFFF, 0x8000))
            simple([], poner)
    return s


def programa(semilla):
    """(los 512 KB, cuántas fichas lleva)"""
    r = random.Random(semilla)
    filas = tabla()
    pcs = {"banco": 0}
    cola = []
    for op in range(256):
        if filas[op][1]:
            cola += fichas_de(r, op, filas[op], pcs)
    r.shuffle(cola)
    rom = bytearray(r.randrange(256) for _ in range(0x80000))
    fijo = bytearray(rom[0x78000:])

    def en_fijo(a, *b):
        fijo[a - 0x8000:a - 0x8000 + len(b)] = bytes(x & 0xFF for x in b)

    # arranque: sin IRQ, la pila, y la RAM con lo que hay en la zona fija
    en_fijo(0x8000, 0x3D, 0x50, 0x48, 0x5F, 0x00, 0x44, 0xA0, 0x00, 0x42, 0x40, 0x00, 0x46, 0x1F, 0x00, 0xB6, 0xA8, 0x07, 0x81, 0x00)
    banco, pc, hechas = 0, 0x6000, []
    trozo = bytearray()
    MAX = 0x1F00
    bancos = []
    for hacer in cola:
        pcs["banco"] = banco
        x = hacer(pc)
        if x is None:
            continue
        b, que = x
        if len(trozo) + len(b) > MAX:
            bancos.append(bytes(trozo))
            banco += 1
            assert banco < 60, "no cabe: %d fichas" % len(hechas)
            trozo, pc = bytearray(), 0x6000
            pcs["banco"] = banco
            x = hacer(pc)
            if x is None:
                continue
            b, que = x
        que.update(banco=banco, pc=pc, largo=len(b))
        hechas.append(que)
        trozo += b
        pc += len(b)
    bancos.append(bytes(trozo))
    for i, t in enumerate(bancos):
        sig = 0x8100 + 8 * (i + 1)
        t = t + bytes((0xA8, 0x07, hi(sig), lo(sig)))                       # JMP al que sigue
        rom[i * 0x2000:i * 0x2000 + len(t)] = t
        en_fijo(0x8100 + 8 * i, 0x38, i, 0xA8, 0x07, 0x60, 0x00)            # SETLN / JMP 6000
    f = 0x8100 + 8 * len(bancos)
    en_fijo(f, 0x3A, 0x07, hi(FIN), lo(FIN), 0x60, 0xFE)                    # la marca del fin y a dar vueltas
    for v in range(0xFFF0, 0x10000, 2):
        en_fijo(v, 0x80, 0x00)
    rom[0x78000:] = fijo
    return bytes(rom), len(hechas)


if __name__ == "__main__":
    imagen, fichas = programa(int(sys.argv[1]))
    with open(sys.argv[2], "wb") as f:
        f.write(imagen)
    print("%d fichas" % fichas)
