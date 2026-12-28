"""Un programa del 68000 inventado, sin nada de ningún juego, para probar el generador (nucleos/m68k_gen) y el código que
escribe. Cada rutina es un caso que el análisis tiene que ver:

  pares       tabla de desplazamientos con registros de dos palabras, a la que se salta desde una rama
  punteros    tabla de punteros cuya primera entrada no se usa
  X e Y/Z     la tabla de X se lee una entrada de más (la primera instrucción de Y) y marca una ranura de la tabla de Z
  OBJETO      un objeto guarda la base de sus rutinas y el desplazamiento de la que le toca, y otra rutina los suma y salta
  TAPADA      una entrada de la tabla lleva a una rutina con dos instrucciones tapadas con ceros
  CORTA       código en 0x0000C0, donde Motorola reserva vectores
  RAM_1/RAM_2 dos rutinas ofuscadas que el programa copia a la RAM de vídeo (por bytes y por palabras) y llama ahí
  BLOQUE      una rutina que el programa copia a la RAM de trabajo en un bloque que lleva además una variable que cambia
              (como sf2koryu y sf2m6)

El mapa es el de CPS1: RAM en 0xFF0000, RAM de vídeo en 0x900000 e IRQ de nivel 2.
"""
import struct

TAM = 0x2000

IRQ, PRINCIPAL_PILA = 0x600, 0x00FFF000
PARES, PUNTEROS, X, ORIGEN_1, ORIGEN_2 = 0x800, 0x900, 0xA00, 0x1000, 0x1040
CORTA = 0xC0
RAM_1, RAM_2 = 0x910900, 0x918900
BLOQUE, ORIGEN_3 = 0x00FF1000, 0x1080
VARIABLE = BLOQUE + 0x40
TA = X + 10                     # la tabla de X: una sola entrada, y detrás va Y
Y = TA + 2
X1 = TA + 0x40
TB = TA + 0x102C                # la primera palabra de Y (0x102E) da, desde TA, con TB + 2
Z = TB - 18
TABLA_PARES, TABLA_PUNTEROS = PARES + 0x1E, PUNTEROS + 0x16
OBJETO, BASE_OBJETO = 0xB00, 0xB40      # sus dos rutinas, a 0x20 y 0x30 de la base
TAPADA = 0xC00
TABLA_TAPADA = TAPADA + 0x12

# Lo que el análisis tiene que encontrar además del flujo directo: {nombre: dirección}
DESTINOS = {
    "pares 0": TABLA_PARES + 8, "pares 1": TABLA_PARES + 0x14,
    "punteros 1": TABLA_PUNTEROS + 12, "punteros 2": TABLA_PUNTEROS + 24,
    "tabla de X": X1, "tabla de Z, entrada 0": TB + 0x10, "tabla de Z, entrada 1": TB + 0x18,
    "objeto, la base antes": BASE_OBJETO + 0x20, "objeto, la base después": BASE_OBJETO + 0x30,
    "tapada, la entrada de antes": TABLA_TAPADA + 4, "tapada con ceros": TABLA_TAPADA + 0x10,
    "código en 0xC0": CORTA, "rutina en RAM por bytes": RAM_1, "rutina en RAM por palabras": RAM_2,
}


class Imagen:
    def __init__(self):
        self.m = bytearray(TAM)
        self.pc = 0

    def en(self, direccion):
        self.pc = direccion

    def w(self, *palabras):
        for p in palabras:
            struct.pack_into(">H", self.m, self.pc, p & 0xFFFF)
            self.pc += 2

    def largo(self, v):
        self.w(v >> 16, v)

    def rama(self, opcode, destino):
        """Bcc.w / BSR.w / BRA.w"""
        self.w(opcode, destino - (self.pc + 2))

    def indexado(self, opcode, registro, destino):
        """(d8,PC,Dn.w): `registro` es el nibble alto de la palabra de extensión"""
        d = destino - (self.pc + 2)
        assert -128 <= d < 128, (hex(destino), d)
        self.w(opcode, registro << 12 | (d & 0xFF))


def contar(im, direccion):
    """addq.w #1,direccion / rts"""
    im.w(0x5279)
    im.largo(direccion)
    im.w(0x4E75)


def programa(modifica=False):
    """La imagen. Con `modifica`, el programa cambia la primera rutina de RAM después de armarla: el código traducido ya no
    vale y la tiene que hacer el intérprete."""
    im = Imagen()
    im.en(0)
    im.largo(PRINCIPAL_PILA)
    im.largo(0x400)
    im.en(26 * 4)
    im.largo(IRQ)
    im.en(CORTA)
    contar(im, 0xFF0006)

    im.en(IRQ)
    im.w(0x5279)
    im.largo(0xFF0004)
    im.w(0x4E73)                                                    # rte

    im.en(0x400)
    im.w(0x46FC, 0x2000, 0x4FF9)                                    # move #$2000,sr / lea $FFF000,a7
    im.largo(PRINCIPAL_PILA)
    im.w(0x7400, 0x7600)                                            # moveq #0,d2 / moveq #0,d3
    for d in range(0xFF0002, 0xFF001E, 2):
        im.w(0x33C2)                                                # move.w d2,d
        im.largo(d)

    # las dos copias, como las hace sf2ce: el destino sale de un desplazamiento y cada byte o palabra se descifra al copiar
    im.w(0x203C)
    im.largo(RAM_1 // 2)
    im.w(0xD080, 0x2040, 0x227C)
    im.largo(ORIGEN_1)
    im.w(0x323C, 15, 0x1019, 0x5600, 0x10C0, 0x51C9, 0xFFF8)         # addq.b #3,d0
    im.w(0x203C)
    im.largo(RAM_2 // 8)
    im.w(0xE788, 0x2040, 0x227C)
    im.largo(ORIGEN_2)
    im.w(0x323C, 7, 0x3019, 0x0640, 0x0018, 0x30C0, 0x51C9, 0xFFF6)  # addi.w #$18,d0

    # la copia en bloque: movea.l #ORIGEN_3,a6 / movea.l #BLOQUE,a4 / move.w #31,d7 / nop / move.l (a6)+,(a4)+ / dbra
    im.w(0x2C7C)
    im.largo(ORIGEN_3)
    im.w(0x287C)
    im.largo(BLOQUE)
    im.w(0x3E3C, 31, 0x4E71, 0x28DE, 0x51CF, 0xFFFA)

    principal = im.pc
    im.w(0x5279)                                                    # addq.w #1,$FF0002
    im.largo(0xFF0002)
    for destino in (PARES, PUNTEROS, Y, X, OBJETO, TAPADA):         # Y antes que X: ver TB
        im.rama(0x6100, destino)
    im.w(0x4EB8, CORTA)                                             # jsr $C0.w
    if modifica:
        im.w(0x0C79, 5)                                             # cmpi.w #5,$FF0002
        im.largo(0xFF0002)
        im.w(0x6608, 0x33FC, 0x5443)                                # bne.s +8 / move.w #addq.w #2,d3,RAM_1
        im.largo(RAM_1)
    im.w(0x203C)
    im.largo(RAM_1 // 2)
    im.w(0xD080, 0x2040, 0x4E90)                                    # jsr (a0)
    im.w(0x203C)
    im.largo(RAM_2 // 8)
    im.w(0xE788, 0x2040, 0x4E90)
    im.w(0x4EB9)                                                    # jsr BLOQUE
    im.largo(BLOQUE)
    im.rama(0x6000, principal)

    im.en(PARES)
    tabla = TABLA_PARES
    im.w(0x3039)
    im.largo(0xFF0002)
    im.w(0x0240, 1, 0xD040, 0xD040)                                 # andi.w #1,d0 / índice * 4
    im.indexado(0x323B, 0, tabla)                                   # move.w tabla(pc,d0.w),d1
    im.indexado(0x303B, 0, tabla + 2)                               # move.w tabla+2(pc,d0.w),d0
    im.w(0x6602, 0x4E75)                                            # bne.s al jmp / rts
    im.indexado(0x4EFB, 1, tabla)                                   # jmp tabla(pc,d1.w)
    assert im.pc == tabla
    im.w(8, 1, 0x14, 1)
    contar(im, 0xFF0008)
    im.w(0xFFFF, 0xFFFF)                                            # que la segunda rutina no se descubra por ir detrás
    contar(im, 0xFF000A)

    im.en(PUNTEROS)
    tabla = TABLA_PUNTEROS
    im.w(0x3039)
    im.largo(0xFF0002)
    im.w(0x0240, 1, 0x5240, 0xD040, 0xD040)                         # índice 4 u 8
    im.indexado(0x207B, 0, tabla)                                   # movea.l tabla(pc,d0.w),a0
    im.w(0x4ED0)
    assert im.pc == tabla
    im.largo(0xFFFFFFFF)
    im.largo(tabla + 12)
    im.largo(tabla + 24)
    contar(im, 0xFF000C)
    im.w(0xFFFF, 0xFFFF)
    contar(im, 0xFF000E)

    im.en(X)
    im.w(0x7000)                                                    # moveq #0,d0
    im.indexado(0x323B, 0, TA)
    im.indexado(0x4EFB, 1, TA)
    assert im.pc == TA
    im.w(X1 - TA)
    im.w(0x102E, 0x0133)                                            # Y: move.b $133(a6),d0
    im.rama(0x6000, Z)
    im.en(X1)
    contar(im, 0xFF0018)

    # el objeto, en $FF0100: la base en $34 y el desplazamiento en $3C, escritos en los dos órdenes
    im.en(OBJETO)
    im.w(0x43F9)                                                    # lea $FF0100,a1
    im.largo(0xFF0100)
    im.w(0x237C)                                                    # move.l #BASE_OBJETO,$34(a1)
    im.largo(BASE_OBJETO)
    im.w(0x0034, 0x337C, 0x0020, 0x003C, 0x6112)                    # move.w #$20,$3C(a1) / bsr.s despachador
    im.w(0x337C, 0x0030, 0x003C, 0x237C)                            # move.w #$30,$3C(a1) / move.l #BASE_OBJETO,$34(a1)
    im.largo(BASE_OBJETO)
    im.w(0x0034, 0x6102, 0x4E75)                                    # bsr.s despachador / rts
    im.w(0x2069, 0x0034, 0xD0E9, 0x003C, 0x4ED0)                    # movea.l $34(a1),a0 / adda.w $3C(a1),a0 / jmp (a0)
    assert im.pc <= BASE_OBJETO
    im.en(BASE_OBJETO)
    im.w(*[0xFFFF] * 0x20)                                          # nada en la base, ni detrás de la primera rutina
    im.en(BASE_OBJETO + 0x20)
    contar(im, 0xFF0014)
    im.en(BASE_OBJETO + 0x30)
    contar(im, 0xFF0016)

    im.en(TAPADA)
    im.w(0x3039)
    im.largo(0xFF0002)
    im.w(0x0240, 2)                                                 # entrada 0 o 1
    im.indexado(0x323B, 0, TABLA_TAPADA)
    im.indexado(0x4EFB, 1, TABLA_TAPADA)
    assert im.pc == TABLA_TAPADA
    im.w(4, 0x10)
    contar(im, 0xFF001A)
    im.w(0xFFFF, 0xFFFF)
    im.w(0x4EB8, CORTA, 0, 0, 0, 0)                                 # jsr $C0.w / ori.b #0,d0 dos veces
    contar(im, 0xFF001C)

    im.en(Z)
    im.w(0x3039)
    im.largo(0xFF0004)
    im.w(0x0240, 2)                                                 # entrada 0 o 1
    im.indexado(0x323B, 0, TB)
    im.indexado(0x4EFB, 1, TB)
    assert im.pc == TB
    im.w(*[0x10, 0x18] * 4)
    im.w(0x5242, 0x4E75, 0xFFFF, 0xFFFF, 0x5442, 0x4E75)

    # Las rutinas, ofuscadas: addq.w #1,d3 / move.w d3,$FF0010 (o 12) / rts / nop...
    def rutina(direccion):
        return struct.pack(">8H", 0x5243, 0x33C3, 0x00FF, direccion & 0xFFFF, 0x4E75, 0x4E71, 0x4E71, 0x4E71)

    im.m[ORIGEN_1:ORIGEN_1 + 16] = bytes((b - 3) & 0xFF for b in rutina(0xFF0010))
    im.m[ORIGEN_2:ORIGEN_2 + 16] = struct.pack(">8H", *((p - 0x18) & 0xFFFF for p in struct.unpack(">8H", rutina(0xFF0012))))
    im.en(ORIGEN_3)
    contar(im, VARIABLE)                                            # addq.w #1,VARIABLE / rts
    return bytes(im.m)
