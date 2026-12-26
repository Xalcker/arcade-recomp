"""Un programa del Z80 que escribe al azar en todo lo que se ve o se oye de una placa (las losetas, los sprites, los registros del
sonido), y las pruebas de G4 y G5 que lo corren en MAME y aquí. Encuentra lo que el juego tarda horas en hacer, o no hace nunca.

Usa cada instrucción que escribe en memoria, con esperas al azar entre una y otra, así que las escrituras caen en cualquier ciclo: también
a la mitad de una instrucción que cruza el fin del cuadro. Falta EX (SP),HL, que nucleos/z80 escribe en el otro orden (su PROCEDENCIA.md).
"""
import os
import random

import compuertas
import oraculo

ROM = 0x4000
CADA_TOQUE = 200000             # ciclos entre un toque y otro del perro guardián


def programa(semilla, zonas, perro, sonido):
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
        if a == sonido and r.random() < 0.7:        # que casi siempre suene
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
    ins(13, "32", sonido)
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
        if ciclos - tocado > CADA_TOQUE:
            tocado = ciclos
            ins(13, "32", perro)
    ins(13, "32", perro)
    ins(10, "C3", 0x0000)
    return bytes(m).ljust(ROM, b"\0")


class AlAzar:
    """Las dos pruebas, para un juego con un Z80. Va delante de compuertas.Compuertas. Lo que pone el juego:"""

    # Las zonas en las que se escribe: (primera dirección, cuántas, cuánto pesa)
    SE_VE = SE_OYE = None
    PERRO = None                    # la dirección del perro guardián
    SONIDO = None                   # la que enciende el sonido con su bit 0

    def programa_como_en_mame(self, semilla, zonas, cuadros, cada):
        """Lo corre en MAME y aquí, con los gráficos y el sonido del padre: las capturas comparadas y el WAV de cada uno."""
        self.con_mame()
        tmp = self.tmp()
        ruta, nuestras = os.path.join(tmp, "programa.bin"), os.path.join(tmp, "nuestras")
        with open(ruta, "wb") as f:
            f.write(programa(semilla, zonas, self.PERRO, self.SONIDO))
        os.mkdir(nuestras)
        de_mame, nuestro = os.path.join(tmp, "mame.wav"), os.path.join(tmp, "nuestro.wav")
        self.mame(self.juego.padre, os.path.join(compuertas.chasis.COMUN, "mame", "programa.lua"), tmp, "-norotate", "-wavwrite", de_mame,
                  MAME_PROGRAMA=ruta, MAME_CADA=cada, MAME_CUADROS=cuadros - 1)
        self.correr(self.roms(), "--programa", ruta, "--sin-entrada", "--frames", cuadros, "--png", nuestras, "--cada", cada, "--wav", nuestro)
        return oraculo.imagenes(os.path.join(tmp, "snap", self.juego.padre), nuestras, cada), de_mame, nuestro

    @compuertas.compuerta(4)
    def test_g4_un_programa_que_escribe_al_azar_se_ve_como_en_mame(self):
        """Sprites en cualquier sitio, el volteo y los bancos, y escrituras a uno y otro lado del corte del cuadro.

        Con otra semilla puede salir algún cuadro distinto en una sola loseta: si la escritura cae en el mismo ciclo del corte, el
        redondeo de los tiempos de MAME decide si se ve (en Pac-Man pasó en 4 de los 19 empates que se miraron). Aquí nunca se ve."""
        r, _, _ = self.programa_como_en_mame(1, self.SE_VE, 200, 1)
        self.assertEqual(len(r["capturas"]), 200)
        self.assertTrue(r["iguales"], [(c["archivo"], c["distintos"], c["caja"]) for c in r["capturas"] if c["distintos"]][:8])

    @compuertas.compuerta(5)
    def test_g5_un_programa_que_escribe_al_azar_suena_como_en_mame(self):
        for semilla in (1, 2, 3):
            with self.subTest(semilla=semilla):
                _, a, b = self.programa_como_en_mame(semilla, self.SE_OYE, 1500, 500)
                self.audios_iguales(a, b)
