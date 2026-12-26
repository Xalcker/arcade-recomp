"""Un programa del Z80 que escribe al azar en todo lo que se ve y se oye en Pac-Man: las losetas, los sprites, el volteo y el sonido.

Usa cada instrucción que escribe en memoria, con esperas al azar entre una y otra, así que las escrituras caen en cualquier ciclo: también
a la mitad de una instrucción que cruza el fin del cuadro. Falta EX (SP),HL, que nucleos/z80 escribe en el otro orden (su PROCEDENCIA.md).
"""
import random

ROM = 0x4000
# (primera dirección, cuántas, cuánto pesa)
VIDEO = ((0x4000, 0x800, 6), (0x4FF0, 0x10, 2), (0x5060, 0x10, 2), (0x5003, 1, 1))
SONIDO = ((0x5040, 0x20, 16), (0x5001, 1, 1))
PERRO = 200000                  # ciclos entre un toque y otro: aguanta 16 cuadros de 50688


def programa(semilla, zonas):
    """Los 16 KB. Toca al perro guardián a tiempo: MAME reinicia la placa a media instrucción, y aquí la instrucción termina."""
    r = random.Random(semilla)
    m = bytearray()
    ciclos = 0

    def ins(t, codigo, *palabras):
        """`t`, los ciclos: solo hacen falta para tocar al perro a tiempo."""
        nonlocal ciclos
        m.extend(bytes.fromhex(codigo))
        for p in palabras:
            m.extend((p & 0xFF, p >> 8))
        ciclos += t

    def byte(v):
        m.append(v & 0xFF)

    def donde():
        ini, n, _ = r.choices(zonas, [z[2] for z in zonas])[0]
        return ini + r.randrange(n), ini + n

    def ld_a(v):
        ins(7, "3E")
        byte(v)

    def una():
        a, fin = donde()
        v, vv, que = r.randrange(256), r.randrange(0x10000), r.randrange(17)
        if a == 0x5001 and r.random() < 0.7:        # que casi siempre suene
            v |= 1
            que = 0
        dos = a + 1 < fin                           # caben dos bytes
        if que <= 1 or (not dos and que in (7, 8, 9, 10, 11)):
            ld_a(v)
            ins(13, "32", a)                        # ld (nn),a
        elif que == 2:
            ins(10, "21", a)
            ins(10, "36")                           # ld (hl),n
            byte(v)
        elif que == 3:
            ins(10, "21", a)
            ld_a(v)
            ins(7, "77")                            # ld (hl),a
        elif que == 4:
            ins(10, "11", a)
            ld_a(v)
            ins(7, "12")                            # ld (de),a
        elif que == 5:
            ins(10, "01", a)
            ld_a(v)
            ins(7, "02")                            # ld (bc),a
        elif que == 6:
            ins(14, "DD 21", a - 5)
            ins(19, "DD 36 05")                     # ld (ix+5),n
            byte(v)
            ins(19, "DD 70 05")                     # ld (ix+5),b
        elif que == 7:
            ins(10, "21", vv)
            ins(16, "22", a)                        # ld (nn),hl
        elif que == 8:
            ins(10, "01", vv)
            ins(20, "ED 43", a)                     # ld (nn),bc
        elif que == 9:
            ins(14, "FD 21", vv)
            ins(20, "FD 22", a)                     # ld (nn),iy
        elif que == 10:
            ins(10, "31", a + 2)
            ins(11, "E5")                           # push hl
        elif que == 11:
            ins(10, "31", a + 2)
            ins(17, "CD", len(m) + 3)               # call a lo que sigue
        elif que == 12:
            ins(10, "21", a)
            ins(11, r.choice(("34", "35")))         # inc (hl) / dec (hl)
        elif que == 13:
            ins(10, "21", a)
            ins(15, "CB")                           # girar o cambiar un bit de (hl)
            byte(r.choice((0x06, 0x86, 0xC6)) | r.randrange(8) << 3 & (0x38 if r.random() < 0.9 else 0))
        elif que == 14:
            ins(14, "FD 21", a + 3)
            ins(23, "FD CB FD")                     # set b,(iy-3)
            byte(0xC6 | r.randrange(8) << 3)
        elif que == 15:
            ins(10, "21", a)
            ins(18, r.choice(("ED 67", "ED 6F")))   # rrd / rld
        else:
            n = min(fin - a, r.choice((1, 2, 5, 40, 700)))
            ins(10, "21", r.randrange(ROM - 0x800))
            ins(10, "11", a)
            ins(10, "01", n)
            ins(21 * n, "ED B0")                    # ldir

    ins(4, "F3")
    ld_a(1)
    ins(13, "32", 0x5001)
    tocado = 0
    while len(m) < ROM - 64:
        una()
        n = r.choice((0, 0, 0, 1, 3, 9, 60))
        if n:                                       # ld b,n / djnz
            ins(7, "06")
            byte(n)
            ins(13 * n - 5, "10 FE")
        for _ in range(r.randrange(4)):
            ins(4, "00")
        if ciclos - tocado > PERRO:
            tocado = ciclos
            ins(13, "32", 0x50C0)
    ins(13, "32", 0x50C0)
    ins(10, "C3", 0x0000)
    return bytes(m).ljust(ROM, b"\0")
