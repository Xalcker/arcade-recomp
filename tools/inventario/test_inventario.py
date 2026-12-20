"""Pruebas de las partes de Python de tools/inventario (la clasificación de diferencias del Z80 y los cambios de texto del K053260).
No necesitan los repos de los juegos; solo las pruebas de `AudioCmp` compilan algo (`audio_cmp.c`) y se saltan sin compilador de C.

    python -m unittest discover -s tools/inventario -p "test_*.py"
"""
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import wave

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import k053260_variantes as kv  # noqa: E402
import m68k_sst as ms  # noqa: E402
import z80_diff as zd  # noqa: E402
import z80_sst as zs  # noqa: E402

BASE = "cb36538f 15 cc00 c955 8ce9 6751 b780 baf0 eda2 a866 0100 636d 158e d484 cc cf 1 1 0 0 W1 6751=15 P0"


def con(linea, campo, valor):
    t = linea.split()
    t[zd.CAMPOS.index(campo)] = valor
    return " ".join(t)


class ClasificacionZ80(unittest.TestCase):
    def test_clase_de_instruccion(self):
        self.assertEqual(zd.clase("3e000000"), "3E")
        self.assertEqual(zd.clase("cb414e63"), "CB 41")
        self.assertEqual(zd.clase("ed5f5046"), "ED 5F")
        self.assertEqual(zd.clase("dd36e25a"), "DD 36")
        self.assertEqual(zd.clase("fdcbb4ab"), "FD CB op=AB")

    def test_solo_r(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "r", "d0"))
        self.assertEqual(zd.categorias(a, b), {"R"})

    def test_solo_xy(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "af", "cc08"))     # F pasa de 00 a 08 (bit 3)
        self.assertEqual(zd.categorias(a, b), {"XY"})

    def test_banderas_documentadas_son_semantica(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "af", "cc01"))     # bit de acarreo
        self.assertEqual(zd.categorias(a, b), {"semantica"})

    def test_ciclos(self):
        a, b = zd.analizar(BASE), zd.analizar(con(BASE, "cyc", "19"))
        self.assertEqual(zd.categorias(a, b), {"ciclos"})

    def test_mismas_escrituras_en_otro_orden(self):
        x = "d5c7e438 11 4043 3327 689d 8c8e 42d7 6228 b8ff 7f35 402f 886f 235e b12b 80 a4 1 1 2 0 W2 235e=9d 235f=68 P0"
        y = "d5c7e438 11 4043 3327 689d 8c8e 42d7 6228 b8ff 7f35 402f 886f 235e b12b 80 a4 1 1 2 0 W2 235f=68 235e=9d P0"
        self.assertEqual(zd.categorias(zd.analizar(x), zd.analizar(y)), {"orden"})

    def test_otra_escritura_es_semantica(self):
        y = BASE.replace("6751=15", "6751=16")
        self.assertEqual(zd.categorias(zd.analizar(BASE), zd.analizar(y)), {"semantica"})

    def test_igual_no_tiene_categorias(self):
        self.assertEqual(zd.categorias(zd.analizar(BASE), zd.analizar(BASE)), set())


def prueba_sst():
    """Una prueba de las SingleStepTests del Z80: LD A,n (3E 55) en 100, con la lectura de un puerto"""
    ini = dict(pc=100, sp=200, a=1, b=2, c=3, d=4, e=5, f=0x40, h=6, l=7, i=8, r=9, ei=0, wz=0, ix=10, iy=11,
               af_=12, bc_=13, de_=14, hl_=15, im=1, p=0, q=0, iff1=1, iff2=0, ram=[[100, 0x3e], [101, 0x55]])
    fin = {k: v for k, v in ini.items() if k != "ram"}
    fin.update(a=0x55, pc=102, r=10)
    ciclos = [[100, None, "----"], [100, None, "r-m-"], [100, 0x3e, "----"], [101, None, "r-m-"], [101, 0x55, "----"],
              [0x1234, 0x77, "-w-o"], [0x2000, 0x41, "-wm-"]]
    return {"name": "3E 0000", "initial": ini, "final": fin, "cycles": ciclos, "ports": [[0x1234, 0x77, "w"], [0x20, 0x99, "r"]]}


def salida_sst(t, **cambios):
    """La línea que escribiría z80_sst.c para `t` si el núcleo hiciera justo lo que dice la prueba (más `cambios`)"""
    f = dict(t["final"])
    d = dict(cyc=len(t["cycles"]), halted=0, **{k: f[k] for k in zs.SALIDA if k in f})
    d.update(cambios)
    escrituras = d.pop("w", [(0x2000, 0x41)])
    puertos = d.pop("io", [(1, 0x1234, 0x77), (0, 0x20, 0x99)])
    s = " ".join(str(d[k]) for k in zs.SALIDA)
    s += " W %d" % len(escrituras) + "".join(" %d %d" % w for w in escrituras)
    s += " P %d" % len(puertos) + "".join(" %d %d %d" % p for p in puertos)
    return s


class SingleStepTestsZ80(unittest.TestCase):
    def clases(self, modela=True, **cambios):
        t = prueba_sst()
        return zs.clases_de(t, zs.analizar_salida(salida_sst(t, **cambios)), modela)

    def test_la_linea_de_entrada_solo_lleva_las_lecturas_de_puerto(self):
        v = zs.linea_entrada(prueba_sst()).split()
        self.assertEqual(len(v), 25 + 1 + 2 * 2 + 1 + 2)       # 25 campos, la RAM (2 pares), una lectura de puerto
        self.assertEqual(v[25:], ["2", "100", "62", "101", "85", "1", "32", "153"])

    def test_salida_igual_no_tiene_clases(self):
        self.assertEqual(self.clases(), set())

    def test_solo_r(self):
        self.assertEqual(self.clases(r=11), {"R"})

    def test_solo_bits_3_y_5_de_f(self):
        self.assertEqual(self.clases(f=0x40 | 0x08), {"XY"})

    def test_otra_bandera_es_banderas(self):
        self.assertEqual(self.clases(f=0x41), {"banderas"})

    def test_registro_o_pc_distintos(self):
        self.assertEqual(self.clases(pc=101), {"regs"})
        self.assertEqual(self.clases(b=3), {"regs"})

    def test_ciclos(self):
        self.assertEqual(self.clases(cyc=10), {"ciclos"})

    def test_mismas_escrituras_en_otro_orden(self):
        t = prueba_sst()
        t["cycles"] += [[0x2001, 0x42, "-wm-"]]
        o = zs.analizar_salida(salida_sst(t, w=[(0x2001, 0x42), (0x2000, 0x41)]))
        self.assertEqual(zs.clases_de(t, o, True), {"orden"})
        o = zs.analizar_salida(salida_sst(t, w=[(0x2000, 0x41), (0x2001, 0x43)]))
        self.assertEqual(zs.clases_de(t, o, True), {"escrituras"})

    def test_la_escritura_a_un_puerto_no_cuenta_como_escritura_a_la_ram(self):
        self.assertEqual(self.clases(w=[(0x2000, 0x41), (0x1234, 0x77)]), {"escrituras"})

    def test_puertos(self):
        self.assertEqual(self.clases(io=[(1, 0x1234, 0x78), (0, 0x20, 0x99)]), {"puertos"})

    def test_los_registros_internos_solo_se_comparan_si_el_nucleo_los_modela(self):
        self.assertEqual(self.clases(modela=True, wz=5), {"wz"})
        self.assertEqual(self.clases(modela=False, wz=-1, q=-1, p=-1, ei=-1), set())

    def test_familia_del_archivo(self):
        self.assertEqual(zs.familia("3e"), "llana")
        self.assertEqual(zs.familia("cb 46"), "CB")
        self.assertEqual(zs.familia("ed b0"), "ED")
        self.assertEqual(zs.familia("dd 36"), "DD")
        self.assertEqual(zs.familia("fd cb __ 46"), "FDCB")


class SingleStepTests68000(unittest.TestCase):
    def test_cuenta_de_una_familia(self):
        self.assertEqual(ms.cuenta("ADD.w           8065/8065\n"), (8065, 8065))
        self.assertEqual(ms.cuenta("ADD.w           5752/8065  <--\n"), (5752, 8065))

    def test_si_no_imprime_nada_cuenta_como_falla(self):
        self.assertEqual(ms.cuenta(""), (0, 1))

    def test_pide_exactamente_uno_de_sunset_y_nucleo(self):
        # Sin ninguno y con los dos sale con 2 antes de compilar nada (la carpeta de pruebas no se mira)
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(ms.main(["--sst", tmp, "--trabajo", tmp]), 2)
            self.assertEqual(ms.main(["--sst", tmp, "--trabajo", tmp, "--sunset", tmp, "--nucleo", tmp]), 2)

    def test_host_solo_con_nucleo(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(ms.main(["--sst", tmp, "--trabajo", tmp, "--sunset", tmp, "--host", tmp]), 2)


FUENTE_K053260 = """static const uint8_t pan_tab[8][2] = {
    { 0, 0 }, { 127, 0 }, { 116, 52 }, { 104, 73 }, { 90, 90 }, { 73, 104 }, { 52, 116 }, { 0, 127 }
};
static void key_on(K053260Voice *v)
{
    v->position = 0;
    v->counter = 0x1000 - 64;
}
            if (rising & (1 << i))
                key_on(&k->v[i]);
            else if (!(d & (1 << i)))
                k->v[i].playing = 0;
        }
        k->keyon = d;
            sl += (v->output * v->volume * pan_tab[v->pan][0]) >> 6;
            sr += (v->output * v->volume * pan_tab[v->pan][1]) >> 6;
"""


class CambiosDeTexto(unittest.TestCase):
    def test_sin_interruptores_no_cambia_nada(self):
        self.assertEqual(kv.variante(FUENTE_K053260, 0, 0, 0), FUENTE_K053260)

    def test_pan(self):
        t = kv.variante(FUENTE_K053260, 1, 0, 0)
        self.assertIn("int32_t pan_tab", t)
        self.assertIn("{ 59870, 26656 }", t)
        self.assertIn(">> 15;", t)
        self.assertNotIn(">> 6;", t)

    def test_keyon(self):
        self.assertIn("v->position = v->kadpcm ? 1 : 0;", kv.variante(FUENTE_K053260, 0, 1, 0))

    def test_keyoff(self):
        self.assertIn("k->v[i].position = 0; k->v[i].output = 0;", kv.variante(FUENTE_K053260, 0, 0, 1))

    def test_la_salida_del_arnes_se_reconoce(self):
        linea = ("modo 4 (+ADPCM): 200 escenarios; con alguna muestra distinta: 49 (24.5 %); "
                 "muestras distintas: 34885 de 433479 (8.05 %); diferencia máxima: 54790; primera diferencia en la muestra 1667 de media")
        self.assertIsNotNone(kv.PATRON.match(linea))


class AudioCmp(unittest.TestCase):
    """audio_cmp.c con tonos sintéticos: solo corre si hay un compilador de C (clang, gcc o cc en el PATH)."""

    @classmethod
    def setUpClass(cls):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            raise unittest.SkipTest("sin compilador de C")
        cls.dir = tempfile.TemporaryDirectory()
        cls.exe = os.path.join(cls.dir.name, "audio_cmp" + (".exe" if os.name == "nt" else ""))
        orden = [cc, "-O1", "-w", "-o", cls.exe, os.path.join(os.path.dirname(os.path.abspath(__file__)), "audio_cmp.c")]
        if os.name != "nt":
            orden.append("-lm")
        subprocess.run(orden, check=True)

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def wav(self, nombre, tasa, amplitud, retraso=0, segundos=2.0, frecuencia=440.0):
        """Escribe un tono estéreo de 16 bits; retraso, en muestras a esa tasa, lo atrasa."""
        ruta = os.path.join(self.dir.name, nombre)
        n = int(tasa * segundos)
        datos = bytearray()
        for i in range(n):
            v = int(amplitud * math.sin(2 * math.pi * frecuencia * (i - retraso) / tasa))
            datos += struct.pack("<hh", v, v)
        with wave.open(ruta, "wb") as w:
            w.setnchannels(2)
            w.setsampwidth(2)
            w.setframerate(tasa)
            w.writeframes(bytes(datos))
        return ruta

    def correr(self, *archivos):
        return subprocess.run([self.exe, *archivos], capture_output=True, encoding="utf-8", check=True).stdout

    def test_cociente_de_niveles_con_otra_tasa(self):
        ref = self.wav("ref.wav", 48000, 10000)
        a = self.wav("a.wav", 55930, 20000)
        salida = self.correr(ref, a)
        m = re.search(r"cociente (\d+\.\d+) \(izquierda", salida)
        self.assertIsNotNone(m, salida)
        self.assertAlmostEqual(float(m.group(1)), 2.0, delta=0.05)

    def test_desfase_entre_a_y_b(self):
        ref = self.wav("ref.wav", 48000, 10000)
        a = self.wav("a.wav", 48000, 10000)
        b = self.wav("b.wav", 48000, 10000, retraso=20)
        salida = self.correr(ref, a, b)
        m = re.search(r"desfase mediano ([+-]\d+) muestras", salida)
        self.assertIsNotNone(m, salida)
        self.assertEqual(int(m.group(1)), 20)

    def test_rechaza_un_archivo_que_no_es_wav(self):
        ruta = os.path.join(self.dir.name, "no_es_wav.wav")
        with open(ruta, "wb") as f:
            f.write(b"x" * 100)
        r = subprocess.run([self.exe, ruta, ruta], capture_output=True, encoding="utf-8")
        self.assertNotEqual(r.returncode, 0)


if __name__ == "__main__":
    unittest.main()
