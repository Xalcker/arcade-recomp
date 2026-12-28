"""Pruebas del chasis común de las placas (placas/comun), sin las ROM de ningún juego.

    python -m unittest discover -s placas/comun/tests -p "test_*.py"

Hace falta un compilador de C (clang, gcc o cc); sin él se saltan las pruebas en C.
"""
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

import chasis
import sets_desde_ficha

AQUI = os.path.dirname(os.path.abspath(__file__))
GENERADOR = os.path.join(chasis.COMUN, "tools", "sets_desde_ficha.py")


def ejecutar(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, encoding="utf-8", errors="replace", **kw)


class EnC(unittest.TestCase):
    """Cada pieza del chasis con un juego o una placa inventados. El run está en test_run.py."""

    def correr(self, nombre, fuentes=(), incluir=(), opciones=()):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, nombre + (".exe" if os.name == "nt" else ""))
            cmd = [cc, "-std=c99", "-Wall", "-Wextra", "-O2", "-D_CRT_SECURE_NO_WARNINGS"]
            for i in chasis.INCLUIR + list(incluir):
                cmd += ["-I", i]
            c = ejecutar(cmd + list(opciones) + ["-o", exe, os.path.join(AQUI, nombre + ".c")] + list(fuentes or chasis.SIN_PLACA))
            self.assertEqual((c.returncode, c.stderr.strip() if "clang" in os.path.basename(cc) else ""), (0, ""), c.stderr)
            carpeta = os.path.join(d, "vacia")
            os.mkdir(carpeta)
            r = ejecutar([exe, carpeta])
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertRegex(r.stdout, r"\d+ comprobaciones, 0 fallos")

    def test_el_cargador(self):
        self.correr("test_roms")

    def test_el_volcado_del_oraculo(self):
        self.correr("test_oraculo")

    def test_el_estado_guardado(self):
        self.correr("test_estado_placa")

    def test_el_reparto_del_tiempo(self):
        self.correr("test_reparto", [chasis.REPARTO])

    def test_el_planificador(self):
        nucleos = [os.path.join(chasis.NUCLEOS, n) for n in ("bus", "m68k", "m68k_irq", "m68k_placa")]
        fuentes = chasis.FUENTES + [chasis.RECOMP] + [os.path.join(n, os.path.basename(n) + ".c") for n in nucleos[:3]]
        self.correr("test_planificador", fuentes, [os.path.join(AQUI, "prueba")] + nucleos)

    def test_el_planificador_con_un_z80(self):
        nucleos = [os.path.join(chasis.NUCLEOS, n) for n in ("bus_z80", "z80", "z80_placa", "m68k")]        # m68k, por metrica.h
        fuentes = chasis.FUENTES + [chasis.RECOMP] + [os.path.join(n, os.path.basename(n) + ".c") for n in nucleos[:2]]
        self.correr("test_planificador_z80", fuentes, [os.path.join(AQUI, "prueba")] + nucleos, ("-DPLACA_CPU_Z80",))

    def test_el_planificador_con_las_cpu_de_la_familia_del_6809(self):
        for cpu, opciones in (("konami", ()), ("m6809", ()), ("m6809", ("-DREPARTO=1",))):
            with self.subTest(cpu=cpu, opciones=opciones):
                nucleos = [os.path.join(chasis.NUCLEOS, n) for n in (cpu, cpu + "_placa", "m68k")]
                self.correr("test_planificador_6809", chasis.FUENTES + [os.path.join(nucleos[0], cpu + ".c")], [os.path.join(AQUI, "prueba")] + nucleos,
                            ("-DPLACA_CPU_" + cpu.upper(),) + opciones)


class Tablas(unittest.TestCase):
    def test_las_tablas_de_todos_los_juegos_estan_al_dia(self):
        r = ejecutar([sys.executable, GENERADOR, "--comprobar"], env=dict(os.environ, PYTHONUTF8="1"))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_juego_json_dice_lo_de_la_ficha(self):
        """Con el padre primero, y solo con los archivos que pide el cargador: los que la placa no lee no hacen falta para jugar."""
        for juego, placa in sorted(sets_desde_ficha.placas().items()):
            with self.subTest(juego=juego):
                carpeta = os.path.join(chasis.RAIZ, "juegos", juego)
                with open(os.path.join(carpeta, "juego.json"), encoding="utf-8") as f:
                    datos = json.load(f)
                with open(os.path.join(carpeta, "ficha.md"), encoding="utf-8") as f:
                    _, campos, sets, _ = sets_desde_ficha.comun.parsear_ficha(f.read())
                tabla, _ = sets_desde_ficha.comun.tabla_de_sets(campos["Sets"])
                self.assertEqual((datos["id"], datos["sets"][0]["set"], datos["sets"][0]["padre"]), (juego, juego, None))
                self.assertEqual({s["set"]: s["titulo"] for s in datos["sets"]}, {s: t.titulo for s, t in tabla.items()})
                todos = {(r.nombre, r.tam, r.crc) for _, roms in sets.values() for r in roms}
                for s in datos["sets"]:
                    pide = {(r["nombre"], r["tam"], r["crc"]) for r in s["roms"]}
                    self.assertEqual(len(pide), len(s["roms"]), "%s repite archivos" % s["set"])
                    tiene = {(r.nombre, r.tam, r.crc): r for r in sets[s["set"]][1]}
                    self.assertLessEqual(pide, set(tiene))
                    for r in s["roms"]:
                        otros = {n for n, tam, crc in todos if (tam, crc) == (r["tam"], r["crc"])} - {r["nombre"]}
                        de_chip = sets_desde_ficha.comun.otros_nombres_de_dispositivo(r["nombre"])
                        self.assertEqual(r.get("tambien", []), sorted(otros) + de_chip)
                        self.assertLessEqual({tiene[r["nombre"], r["tam"], r["crc"]].merge} - {None, "", r["nombre"]}, otros)
                    for r in (tiene[k] for k in set(tiene) - pide):
                        self.assertTrue(r.estado == "nodump" or r.region not in placa.REGIONES, "%s: falta %s" % (s["set"], r.nombre))

    def test_un_juego_que_no_existe(self):
        r = ejecutar([sys.executable, GENERADOR, "--comprobar", "pacman"], env=dict(os.environ, PYTHONUTF8="1"))
        self.assertEqual(r.returncode, 2)

    def test_los_juegos_de_cada_placa(self):
        """Salen de los CMakeLists.txt. Ninguna placa los anota, y ninguna tabla de sets se queda sin generador."""
        self.assertLessEqual({"ssriders", "tmnt2"}, set(chasis.juegos_de("konami-tmnt2")))
        self.assertLessEqual({"ffight", "sf2", "sf2ce", "sf2hf", "sfzch"}, set(chasis.juegos_de("cps1")))
        self.assertEqual(chasis.juegos_de("cps"), [])
        con_tabla = [os.path.basename(os.path.dirname(os.path.dirname(r))) for r in
                     glob.glob(os.path.join(chasis.RAIZ, "juegos", "*", "src", "*_sets.c"))]
        self.assertEqual(sorted(sets_desde_ficha.placas()), sorted(con_tabla))

    def test_las_rarezas_de_un_set_que_no_esta_en_la_ficha(self):
        """Un nombre mal escrito en rarezas.py no pasa en silencio, ni uno que la placa no sabría usar."""
        todas = sets_desde_ficha.placas()
        for juego, raras in (("sf2", {"sf2rkk": {"hermana": True}}), ("snowbros", {"snowbrosa": {"hermana": True}})):
            with self.subTest(juego=juego), mock.patch.object(sets_desde_ficha, "rarezas", lambda _, r=raras: r):
                with self.assertRaisesRegex(SystemExit, "%s: rarezas.py" % juego):
                    sets_desde_ficha.generar(juego, todas[juego])


class Capas(unittest.TestCase):
    """El chasis no conoce ninguna placa, y nada de lo que hace vuelve a escribirse en una."""

    def test_el_chasis_no_nombra_a_ninguna_placa(self):
        carpeta = os.path.join(chasis.COMUN, "src")
        for n in sorted(os.listdir(carpeta)):
            with open(os.path.join(carpeta, n), encoding="utf-8") as f:
                codigo = re.sub(r"/\*.*?\*/", "", f.read(), flags=re.DOTALL)
            self.assertIsNone(re.search(r"\b(cps1|kt2|snowbros|xmen|sb|xm|ss|tmnt2)_\w+|\b(Cps1|Kt2|Snowbros|Xmen)\b", codigo, re.I), n)

    def test_solo_el_chasis_lo_hace(self):
        vistos = 0
        for base in ("placas", "juegos"):
            for raiz, carpetas, nombres in os.walk(os.path.join(chasis.RAIZ, base)):
                rel = os.path.relpath(raiz, chasis.RAIZ).replace(os.sep, "/")
                if rel == "placas/comun":
                    carpetas[:] = []
                    continue
                if os.path.basename(raiz) not in ("src", "tools"):
                    continue
                for n in nombres:
                    if not n.endswith(".c"):
                        continue
                    vistos += 1
                    with open(os.path.join(raiz, n), encoding="utf-8") as f:
                        codigo = f.read()
                    prohibido = {'"# oraculo': "escribe el volcado", "estado_empaquetar(": "empaqueta su estado",
                                 "RIFF": "escribe un WAV"}
                    if not n.endswith("check.c"):       # los <id>check dicen el SHA-1 de la ROM ya armada
                        prohibido["sha1_hex("] = "comprueba ROM"
                    if n.endswith("run.c"):
                        prohibido["int main("] = "tiene un main"
                    for texto, que in prohibido.items():
                        self.assertFalse(texto in codigo, "%s/%s %s por su cuenta" % (rel, n, que))
        self.assertGreater(vistos, 40)

    def test_el_estado_aparta_lo_que_no_es_del_planificador(self):
        """plan.fijo lleva punteros: si una placa lo guardara, su estado no serviría en otra corrida del programa."""
        vistos = [r for b in ("placas/*/src", "juegos/*/src") for r in glob.glob(os.path.join(chasis.RAIZ, *b.split("/"), "*_estado.c"))]
        self.assertGreaterEqual(len(vistos), 4)
        for ruta in vistos:
            with open(ruta, encoding="utf-8") as f:
                self.assertIn("ESTADO_APARTE(e, g->plan.fijo);", f.read(), ruta)


class Archivos(unittest.TestCase):
    def test_finales_de_linea_lf(self):
        for raiz, carpetas, nombres in os.walk(chasis.COMUN):
            carpetas[:] = [c for c in carpetas if c != "__pycache__"]
            for n in nombres:
                with open(os.path.join(raiz, n), "rb") as f:
                    self.assertNotIn(b"\r", f.read(), os.path.join(raiz, n))


if __name__ == "__main__":
    unittest.main()
