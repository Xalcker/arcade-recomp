"""Un programa del Z80 inventado para probar el generador (nucleos/z80_gen) y el bucle (nucleos/z80_placa) sin ninguna ROM.

Usa el mapa de placa_gen.c: ROM en 0000-0FFF y en 8000-8FFF, y RAM en 4000-47FF. Hay un caso de cada forma de llegar a código, y
DESTINOS dice dónde debe encontrar el generador cada uno. Al correr, cada parte deja su marca en la RAM.
"""
TAM = 0x9000
VUELTAS = 0x4000        # cuántas veces pasó por el bucle (16 bits)
IRQS = 0x4002           # cuántas IRQ atendió
TABLA_1, TABLA_2 = 0x4003, 0x4004       # las entradas de la tabla de saltos
CRUCE, APILADA, EN_RAM = 0x4005, 0x4006, 0x4007
EN_LINEA, LINEA_1, LINEA_2 = 0x4008, 0x4009, 0x400A     # el dato que va detrás de una llamada, y las entradas de una tabla así
VUELTA_1, VUELTA_2 = 0x400B, 0x400C                     # las dos direcciones a las que puede llevar un RET
MITADES = 0x400D
REGISTRO_1, REGISTRO_2 = 0x400E, 0x400F                 # las entradas de una tabla que se pasa en DE
VARIA = 0x4010                                          # lo que dejó la rutina de la RAM que cambia cada vez
VECTOR = 0x00F0         # la entrada de la tabla de IM 2

DESTINOS = {
    "reset": 0x0000, "RST 08": 0x0008, "bucle": 0x0120, "subrutina": 0x0200, "otro tramo": 0x8100, "de vuelta": 0x0260,
    "manejador de IM 2": 0x0300, "rama que casi no se toma": 0x0310,
}
CON_TABLAS = {"tabla, entrada 0": 0x0240, "tabla, entrada 1": 0x0250, "dirección apilada": 0x0280,      # las heurísticas
              "tras el dato de una llamada": 0x0382, "tabla tras una llamada, entrada 0": 0x0390,
              "tabla tras una llamada, entrada 1": 0x03A0, "RET a una dirección apilada": 0x03D0, "la otra": 0x03E0,
              "JP (IY) cargado por mitades": 0x03F0, "tabla en un registro, entrada 0": 0x0450, "tabla en un registro, entrada 1": 0x0460}
SOLO_EN_LA_TRAZA = 0x0340       # ningún salto lleva ahí
EN_LA_RAM = 0x4100              # donde el programa copia una rutina
MODIFICADA = 0x4120             # y donde arma otra, distinta cada vez


def programa(im=2):
    m = bytearray(TAM)

    def b(pc, *codigo):
        """`codigo`: textos en hexadecimal; una dirección va como (dir,) y un byte, como un número."""
        for c in codigo:
            c = bytes((c[0] & 0xFF, c[0] >> 8)) if isinstance(c, tuple) else bytes.fromhex(c) if isinstance(c, str) else bytes((c,))
            m[pc:pc + len(c)] = c
            pc += len(c)
        return pc

    b(0x0000, "F3 31", (0x4800,), "C3", (0x0100,))          # di / ld sp,$4800 / jp $0100
    b(0x0008, "3C C9")                                      # rst 08: inc a / ret
    b(0x0010, "C3", (0x0360,))                              # rst 10: salta por la tabla que va detrás
    b(0x0018, "C3", (0x0370,))                              # rst 18: toma el byte que va detrás
    b(0x0038, "C3", (0x0300,))                              # im 1: el mismo manejador
    b(0x00E0, "3E 77 32", (EN_RAM,), "C9")                  # lo que se copia a la RAM: ld a,$77 / ld (EN_RAM),a / ret
    b(VECTOR, (0x0300,), (0x0FF0,))                         # la segunda entrada apunta a ceros: no parece código
    pc = b(0x0100, "21", (0x00E0,), "11", (EN_LA_RAM,), "01", (6,), "ED B0")    # ld hl / ld de / ld bc / ldir
    pc = b(pc, "3E", VECTOR >> 8, "ED 47", "ED 5E" if im == 2 else "ED 56", "AF FB")    # ld a,página / ld i,a / im n / xor a / ei
    b(pc, "C3", (0x0120,))                                  # jp al bucle
    pc = b(0x0120, "2A", (VUELTAS,), "23 22", (VUELTAS,))   # ld hl,(vueltas) / inc hl / ld (vueltas),hl
    pc = b(pc, "CD", (0x0200,), "7D E6 01 CD", (0x0220,))   # call $0200 / ld a,l / and 1 / call $0220, que salta por la tabla
    b(pc, "C3", (0x8100,))                                  # jp al otro tramo
    b(0x0200, "CF DD 21", (0x4300,))                        # rst 08 / ld ix,$4300
    b(0x0205, "DD 36 05 11 DD 34 05 DD CB 05 46 C8 C9")     # ld (ix+5),$11 / inc (ix+5) / bit 0,(ix+5) / ret z / ret
    b(0x0220, "87 5F 16 00 21", (0x0230,), "19")            # add a,a / ld e,a / ld d,0 / ld hl,tabla / add hl,de
    b(0x0228, "7E 23 66 6F E9")                             # ld a,(hl) / inc hl / ld h,(hl) / ld l,a / jp (hl)
    b(0x0230, (0x0240,), (0x0250,))
    b(0x0240, "3E 01 32", (TABLA_1,), "C9")
    b(0x0250, "3E 02 32", (TABLA_2,), "C9")
    b(0x0260, "21", (0x0280,), "E5 C3", (0x02A0,))          # ld hl,$0280 / push hl / jp $02A0, que acaba en ret
    b(0x02A0, "00 C9")
    pc = b(0x0280, "3E 04 32", (APILADA,), "CD", (EN_LA_RAM,))          # ld a,4 / ld (APILADA),a / call a la RAM
    b(pc, "3A", (IRQS,), "E6 01 20 01 76 C3", (0x0120,))    # con un número par de IRQ espera otra: ... / jr nz,+1 / halt / jp al bucle
    b(0x0300, "F5 3A", (IRQS,), "3C 32", (IRQS,), "28 06 F1 FB ED 4D")  # push af / inc (irqs) / jr z,$0310 / pop af / ei / reti
    b(0x0310, "F1 FB ED 4D")
    b(SOLO_EN_LA_TRAZA, "3C C9")
    b(0x0360, "E1 87 5F 16 00 19 5E 23 56 EB E9")           # pop hl / add a,a / ld e,a / ld d,0 / add hl,de / ld de,(hl) / jp (de)
    b(0x0370, "E1 7E 23 32", (EN_LINEA,), "E9")             # pop hl / ld a,(hl) / inc hl / ld (EN_LINEA),a / jp (hl)
    b(0x0380, "DF C3 3A", (VUELTAS,), "E6 01 D7", (0x0390,), (0x03A0,))     # rst 18, y el $C3 no es un JP / ld a,(vueltas) / and 1 / rst 10
    b(0x0390, "3E 05 32", (LINEA_1,), "C9")
    b(0x03A0, "3E 06 32", (LINEA_2,), "C9")
    # and 1 / ld hl,una / jr z / ld hl,otra / push hl / call $0008 / ret, que salta a la que quedó
    b(0x03B0, "3A", (VUELTAS,), "E6 01 28 05 21", (0x03D0,), "18 03 21", (0x03E0,), "E5 CD", (0x0008,), "C9")
    b(0x03D0, "3E 07 32", (VUELTA_1,), "C9")
    b(0x03E0, "3E 08 32", (VUELTA_2,), "FD 2E F0 FD 26 03 FD E9")           # ... / ld iyl,$F0 / ld iyh,$03 / jp (iy)
    b(0x03F0, "3E 09 32", (MITADES,), "C9")
    pc = b(0x0400, "3A", (VUELTAS,), "E6 01 11", (0x0440,), "CD", (0x0430,))            # ld a,(vueltas) / and 1 / ld de,tabla / call
    pc = b(pc, "3E C6 32", (MODIFICADA,), "3A", (VUELTAS,), "E6 01 32", (MODIFICADA + 1,), "3E C9 32", (MODIFICADA + 2,))
    b(pc, "3E 10 CD", (MODIFICADA,), "32", (VARIA,), "C9")                              # ld a,$10 / call a la RAM / ld (varia),a / ret
    b(0x0430, "26 00 6F 29 19 5E 23 56 EB E9")              # ld h,0 / ld l,a / add hl,hl / add hl,de / ld de,(hl) / jp (de)
    b(0x0440, (0x0450,), (0x0460,))
    b(0x0450, "3E 0A 32", (REGISTRO_1,), "C9")
    b(0x0460, "3E 0B 32", (REGISTRO_2,), "C9")
    b(0x8100, "3E 03 32", (CRUCE,), "CD", (0x0380,), "CD", (0x03B0,), "CD", (0x0400,), "C3", (0x0260,))
    return bytes(m)
