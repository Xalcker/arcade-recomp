#!/usr/bin/env python3
"""Pruebas del programa `arcade`.

Lo que no depende de SDL (test_logica.c) se compila con clang y corre siempre. Con SDL3 se compila además el programa y se corre
entero contra un repo de mentira, con juegos que se preparan y se abren de verdad, sin ventana a la vista y sin ROM.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
import unittest
import zipfile
import zlib

AQUI = os.path.dirname(os.path.abspath(__file__))
ARCADE = os.path.dirname(AQUI)
RAIZ = os.path.dirname(ARCADE)
FRONTAL = os.path.join(RAIZ, "frontal")
COMUN = os.path.join(RAIZ, "placas", "comun", "src")

# Lo que cada set lleva en sus ROM
A, B, OTRA_A = b"a" * 16, b"b" * 32, b"c" * 16

# Un juego de mentira: recibe lo mismo de CMake que los de verdad y, al abrirlo, apunta con qué se abrió
CMAKE = """cmake_minimum_required(VERSION 3.20)
project(%(id)s C)
if(NOT EXISTS "${ARCADE_ROMS}" OR NOT ARCADE_SET OR NOT CMAKE_BUILD_TYPE STREQUAL "Release")
  message(FATAL_ERROR "arcade no dijo las ROM, el set o el tipo de build")
endif()
%(mas)s
add_executable(%(id)s juego.c)
target_compile_definitions(%(id)s PRIVATE _CRT_SECURE_NO_WARNINGS "PREPARADO=\\"${ARCADE_SET}\\"")
"""
JUEGO = """#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(int argc, char **argv)
{
    int codigo = 0;
    FILE *f = fopen("abierto.txt", "a");       /* en la raíz del repo */
    if (!f) return 9;
    fprintf(f, "%s", PREPARADO);
    for (int i = 1; i < argc; i++) {
        fprintf(f, "|%s", argv[i]);
        if (!strcmp(argv[i], "--codigo")) codigo = atoi(argv[i + 1]);
    }
    fprintf(f, "\\n");
    fclose(f);
    return codigo;
}
"""
# Una orden del build que tarda: da tiempo a cancelar
LENTO = """add_custom_command(OUTPUT lento.txt COMMAND ${CMAKE_COMMAND} -E sleep 2 COMMAND ${CMAKE_COMMAND} -E touch lento.txt)
add_custom_target(espera DEPENDS lento.txt)"""

# Un paso de 20 s que deja un punto cada décima y «fin» al acabar; si existe `rapido`, no espera
LATIDOS = """import os, time
rapido = os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), "rapido"))
with open("latidos.txt", "w") as f:
    for i in range(0 if rapido else 200):
        f.write(".")
        f.flush()
        time.sleep(0.1)
    f.write("fin")
open("lento.txt", "w").close()
"""
CON_LATIDOS = """add_custom_command(OUTPUT lento.txt COMMAND "%s" "${CMAKE_CURRENT_SOURCE_DIR}/lento.py")
add_custom_target(espera DEPENDS lento.txt)""" % sys.executable.replace(os.sep, "/")


def correr(comando, **mas):
    return subprocess.run(comando, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=300, **mas)


def rom(nombre, datos, *tambien):
    r = {"nombre": nombre, "tam": len(datos), "crc": "%08x" % zlib.crc32(datos)}
    return dict(r, tambien=list(tambien)) if tambien else r


def juego_json(id_, sets):
    filas = [{"set": s, "padre": None if s == id_ else id_, "anio": "1991", "fabricante": "Nadie", "titulo": titulo, "jugadores": 2,
              "botones": 1, "sin_volcado": 0, "roms": roms} for s, titulo, roms in sets]
    return json.dumps({"id": id_, "sets": filas}, ensure_ascii=False)


def escribir(ruta, datos):
    os.makedirs(os.path.dirname(ruta), exist_ok=True)
    with open(ruta, "wb") as f:
        f.write(datos if isinstance(datos, bytes) else datos.encode("utf-8"))


@unittest.skipUnless(shutil.which("clang"), "hace falta clang")
class Logica(unittest.TestCase):
    def test_logica(self):
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "test_logica.exe")
            r = correr(["clang", "-std=c99", "-Wall", "-Wextra", "-Werror", "-D_CRT_SECURE_NO_WARNINGS", "-I", os.path.join(ARCADE, "src"),
                        "-I", os.path.join(FRONTAL, "src"), "-I", FRONTAL, "-I", COMUN, "-o", exe, os.path.join(AQUI, "test_logica.c")]
                       + [os.path.join(ARCADE, "src", f) for f in ("json.c", "catalogo.c", "carpetas.c", "lista.c")]
                       + [os.path.join(FRONTAL, "src", "dibujo.c")])
            self.assertEqual(r.returncode, 0, r.stderr)
            r = correr([exe])
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn(" 0 fallos", r.stdout)


class Programa(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        if not all(shutil.which(h) for h in ("cmake", "ninja", "clang")):
            raise unittest.SkipTest("hacen falta cmake, ninja y clang")
        cls.tmp = tempfile.mkdtemp(prefix="arcade_")
        cls.addClassCleanup(shutil.rmtree, cls.tmp, True)
        build = os.path.join(cls.tmp, "build")
        r = correr(["cmake", "-S", ARCADE, "-B", build, "-G", "Ninja", "-DCMAKE_C_COMPILER=clang", "-DCMAKE_BUILD_TYPE=Release"])
        if "arcade necesita SDL3" in r.stderr:
            raise unittest.SkipTest("sin SDL3 (define SDL3_DIR)")
        if r.returncode == 0:
            r = correr(["cmake", "--build", build])
        if r.returncode != 0 or "warning:" in r.stdout:
            raise AssertionError("no compiló limpio:\n" + r.stdout + r.stderr)
        cls.exe = os.path.join(build, "arcade.exe" if os.name == "nt" else "arcade")

    def setUp(self):
        # Con espacios y acentos, que es lo que se rompe en Windows
        self.repo = os.path.join(tempfile.mkdtemp(dir=self.tmp), "mi compu ñandú")
        self.roms = os.path.join(self.repo, "roms")
        self.juego("mentira", [("mentira", "Beta (World)", [rom("a.bin", A), rom("b.bin", B)]),
                               ("mentiraj", "Beta (Japan)", [rom("a.bin", OTRA_A), rom("bj.bin", B, "b.bin")])])
        self.juego("otro", [("otro", "Alfa", [rom("z.bin", b"z")])])
        for nombre, datos in (("a.bin", A), ("b.bin", B), ("mentiraj/a.bin", OTRA_A)):
            escribir(os.path.join(self.roms, "mentira", nombre), datos)

    def juego(self, id_, sets, mas="", fuente=JUEGO):
        carpeta = os.path.join(self.repo, "juegos", id_)
        escribir(os.path.join(carpeta, "juego.json"), juego_json(id_, sets))
        escribir(os.path.join(carpeta, "CMakeLists.txt"), CMAKE % {"id": id_, "mas": mas})
        escribir(os.path.join(carpeta, "juego.c"), fuente)

    def arcade(self, *args, **mas):
        entorno = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy")
        return correr([self.exe, "--repo", self.repo] + list(args), env=entorno, **mas)

    def ventana(self, guion, *args):
        """Corre la ventana con ese guion y sale tres vueltas después de su última línea."""
        ruta = os.path.join(self.repo, "guion.txt")
        escribir(ruta, guion)
        cuadros = 3 + max([int(linea.split()[1]) for linea in guion.splitlines()] or [0])
        return self.arcade("--guion", ruta, "--cuadros", str(cuadros), *args)

    @staticmethod
    def pasos(*acciones, desde=2):
        return "".join("%d %d %s\n" % (desde + 2 * i, desde + 2 * i + 1, a) for i, a in enumerate(acciones))

    def abiertos(self):
        """Lo que apuntó el juego de mentira: una lista por cada vez que se abrió, con el set preparado y sus argumentos."""
        ruta = os.path.join(self.repo, "abierto.txt")
        if not os.path.isfile(ruta):
            return []
        with open(ruta, "rb") as f:
            texto = f.read()
        # En Windows los argumentos llegan al juego en la página de códigos del sistema
        for codigo in ("utf-8", "mbcs" if os.name == "nt" else "utf-8"):
            try:
                return [linea.split("|") for linea in texto.decode(codigo).splitlines()]
            except UnicodeDecodeError:
                pass
        raise AssertionError(texto)

    def carpeta_de_mentira(self):
        return os.path.join(self.roms, "mentira").replace(os.sep, "/")

    # -- la lista y las ROM

    def test_lista(self):
        r = self.arcade("--lista")
        self.assertEqual((r.returncode, r.stderr), (0, ""))
        self.assertEqual(r.stdout.splitlines(), ["otro         sin ROM       Alfa (0 de 1 versiones con sus ROM)",
                                                 "mentira      por preparar  Beta (2 de 2 versiones con sus ROM)"])
        self.assertEqual(self.arcade("--lista", "JAPAN").stdout, "mentiraj     por preparar  Beta (Japan)\n")
        self.assertEqual(len(self.arcade("--lista", "mentira").stdout.splitlines()), 2)
        r = self.arcade("--lista", "nada")
        self.assertEqual((r.returncode, r.stdout), (1, ""))

    def test_un_juego_json_roto_no_estorba(self):
        escribir(os.path.join(self.repo, "juegos", "roto", "juego.json"), "{\n\"id\": }")
        r = self.arcade("--lista")
        self.assertEqual((r.returncode, len(r.stdout.splitlines())), (0, 2))
        self.assertIn("roto: línea 2", r.stderr)

    def test_los_juegos_de_este_repo(self):
        r = correr([self.exe, "--repo", RAIZ, "--lista"])
        self.assertEqual((r.returncode, r.stderr), (0, ""))
        juegos = [d for d in os.listdir(os.path.join(RAIZ, "juegos")) if os.path.isfile(os.path.join(RAIZ, "juegos", d, "juego.json"))]
        self.assertEqual(sorted(linea.split()[0] for linea in r.stdout.splitlines()), sorted(juegos))

    def test_verificar(self):
        r = self.arcade("--verificar", "mentira", "mentiraj")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("mentira: completo (%s)" % self.carpeta_de_mentira(), r.stdout)
        self.assertIn("2 de 2 sets completos", r.stdout)
        r = self.arcade("--verificar")
        self.assertEqual(r.returncode, 1)
        self.assertRegex(r.stdout, r"otro: no se encontraron las ROM: van en una carpeta llamada otro")

    def test_lo_que_se_dice_de_unas_rom_que_no_valen(self):
        def dice(set_="mentira"):
            r = self.arcade("--verificar", set_)
            self.assertEqual(r.returncode, 1, r.stdout)
            return r.stdout
        a, b = (os.path.join(self.roms, "mentira", n) for n in ("a.bin", "b.bin"))
        os.remove(b)
        self.assertRegex(dice(), r"faltan 1 de 2 archivos en .*/roms/mentira: b\.bin")
        escribir(b, B[:-1])
        self.assertRegex(dice(), r"b\.bin mide 31 bytes y debería medir 32")
        escribir(b, b"x" * 32)
        self.assertRegex(dice(), r"b\.bin tiene el CRC [0-9a-f]{8} y debería ser %08x" % zlib.crc32(B))
        self.assertIn("mentira      por preparar", self.arcade("--lista").stdout)     # la lista solo mira nombres y tamaños
        escribir(b, B)
        # El del padre se llama igual que el que le falta al clon, pero es otro
        os.remove(os.path.join(self.roms, "mentira", "mentiraj", "a.bin"))
        self.assertRegex(dice("mentiraj"), r"faltan 1 de 2 archivos: .*/mentira/a\.bin tiene el CRC")
        shutil.rmtree(os.path.join(self.roms, "mentira"))
        escribir(os.path.join(self.roms, "mentira.7z"), b"7z")
        self.assertRegex(dice("mentiraj"), r"/roms/mentira\.7z es un \.7z, que no se lee: pásalo a \.zip o descomprímelo")
        os.makedirs(os.path.join(self.roms, "mentira"))
        self.assertIn("es un .7z", dice())
        self.assertFalse(os.path.exists(a))

    def comprimir(self, set_, *archivos):
        """<roms>/<set>.zip con esos [(nombre, datos)]."""
        with zipfile.ZipFile(os.path.join(self.roms, set_ + ".zip"), "w", zipfile.ZIP_DEFLATED) as z:
            for nombre, datos in archivos:
                z.writestr(nombre, datos)

    def test_las_rom_en_zip(self):
        """Los tres formatos de MAME. Al juego se le da la carpeta que contiene los .zip."""
        shutil.rmtree(os.path.join(self.roms, "mentira"))
        for formato, zips in (("merged", {"mentira": [("a.bin", A), ("b.bin", B), ("mentiraj/con otro nombre.bin", OTRA_A)]}),
                              ("split", {"mentira": [("a.bin", A), ("b.bin", B)], "mentiraj": [("a.bin", OTRA_A)]}),
                              ("non-merged", {"mentira": [("a.bin", A), ("b.bin", B)], "mentiraj": [("a.bin", OTRA_A), ("bj.bin", B)]})):
            with self.subTest(formato):
                for set_, archivos in zips.items():
                    self.comprimir(set_, *archivos)
                r = self.arcade("--verificar", "mentira", "mentiraj")
                self.assertEqual(r.returncode, 0, r.stdout)
                for s in ("mentira", "mentiraj"):
                    self.assertIn("%s: completo (%s)" % (s, self.roms.replace(os.sep, "/")), r.stdout)
                self.assertIn("(2 de 2 versiones con sus ROM)", self.arcade("--lista").stdout)
        os.remove(os.path.join(self.roms, "mentira.zip"))           # non-merged: el clon no necesita al padre
        r = self.arcade("mentiraj")
        self.assertEqual((r.returncode, r.stderr), (0, ""), r.stdout)
        self.assertEqual(self.abiertos(), [["mentiraj", self.roms.replace(os.sep, "/"), "--set", "mentiraj"]])

    def test_la_rom_de_un_dispositivo(self):
        """No va en el set, sino en el .zip del dispositivo o en su carpeta, con los sets o junto a la carpeta del juego."""
        self.juego("chip", [("chip", "Con chip", [rom("c.bin", A), rom("qs/d.bin", B, "d.bin", "../qs/d.bin")])])
        carpeta = self.roms.replace(os.sep, "/")
        self.comprimir("qs", ("d.bin", B))
        r = self.arcade("--verificar", "chip")
        self.assertIn("no se encontraron las ROM", r.stdout)        # la comparten otros juegos: no dice nada de este
        self.comprimir("chip", ("c.bin", A))
        self.assertIn("chip: completo (%s)" % carpeta, self.arcade("--verificar", "chip").stdout)
        os.remove(os.path.join(self.roms, "qs.zip"))
        r = self.arcade("--verificar", "chip")
        self.assertEqual(r.returncode, 1)
        self.assertRegex(r.stdout, r"faltan 1 de 2 archivos en .*/roms: qs/d\.bin")
        escribir(os.path.join(self.roms, "qs", "d.bin"), B)
        self.assertIn("chip: completo (%s)" % carpeta, self.arcade("--verificar", "chip").stdout)
        os.remove(os.path.join(self.roms, "chip.zip"))
        escribir(os.path.join(self.roms, "chip", "c.bin"), A)
        self.assertIn("chip: completo (%s/chip)" % carpeta, self.arcade("--verificar", "chip").stdout)
        shutil.rmtree(os.path.join(self.roms, "qs"))
        self.comprimir("qs", ("d.bin", B))
        self.assertIn("chip: completo (%s/chip)" % carpeta, self.arcade("--verificar", "chip").stdout)

    def test_lo_que_se_dice_de_un_zip_que_no_vale(self):
        def dice(set_="mentira"):
            r = self.arcade("--verificar", set_)
            self.assertEqual(r.returncode, 1, r.stdout)
            return r.stdout
        shutil.rmtree(os.path.join(self.roms, "mentira"))
        self.comprimir("mentiraj", ("a.bin", OTRA_A))               # split, sin el del padre
        self.assertRegex(dice("mentiraj"), r"faltan 1 de 2 archivos en .*/roms: bj\.bin")
        self.assertIn("no se encontraron las ROM", dice())          # el de otro set no dice nada de este
        self.comprimir("mentira", ("a.bin", B[:-1]))
        self.assertRegex(dice(), r"faltan 2 de 2 archivos en .*/roms: a\.bin, b\.bin")
        zip_ = os.path.join(self.roms, "mentira.zip")
        escribir(zip_, b"PK")
        self.assertRegex(dice(), r"faltan 2 de 2 archivos: .*/roms/mentira\.zip no es un zip")
        # Con el índice bien y los datos dañados, la lista no lo ve; al preparar, sí
        self.comprimir("mentira", ("a.bin", A), ("b.bin", B))
        with open(zip_, "r+b") as f:
            f.seek(30 + len("a.bin"))
            f.write(b"\xff\xff")
        self.assertIn("mentira      por preparar", self.arcade("--lista").stdout)
        self.assertRegex(dice(), r"faltan 1 de 2 archivos: .*/roms/mentira\.zip está dañado")

    def test_cada_set_en_su_carpeta(self):
        """Como en MAME: el clon al lado de su padre, con solo lo suyo. Al juego se le da la carpeta que contiene las dos."""
        shutil.move(os.path.join(self.roms, "mentira", "mentiraj"), os.path.join(self.roms, "mentiraj"))
        r = self.arcade("--verificar", "mentira", "mentiraj")
        self.assertEqual(r.returncode, 0, r.stdout)
        self.assertIn("mentiraj: completo (%s)" % self.roms.replace(os.sep, "/"), r.stdout)

    def test_otros_nombres_y_la_carpeta_de_otro_clon(self):
        """El cargador también busca con los otros nombres que da la ficha y en las carpetas de los demás sets."""
        self.juego("raro", [("raro", "Gama", [rom("r.bin", A, "viejo.bin", "nuevo.bin")]), ("rarob", "Gama (B)", [rom("s.bin", B)]),
                            ("raroc", "Gama (C)", [rom("s.bin", B)])])
        escribir(os.path.join(self.roms, "raro", "nuevo.bin"), A)
        escribir(os.path.join(self.roms, "raro", "raroc", "s.bin"), B)
        r = self.arcade("--verificar", "raro", "rarob", "raroc")
        self.assertEqual(r.returncode, 0, r.stdout)

    def test_carpetas_de_rom(self):
        lejos = os.path.join(self.repo, "lejos")
        shutil.move(self.roms, lejos)
        os.makedirs(os.path.join(self.repo, "vacía"))
        self.assertIn("mentira      sin ROM", self.arcade("--lista").stdout)
        r = self.arcade("--roms", "vacía;lejos", "--lista", cwd=self.repo)                 # relativas a donde está uno
        self.assertIn("mentira      por preparar", r.stdout)
        self.assertIn("mentira      por preparar", self.arcade("--lista").stdout)          # se recuerdan
        with open(os.path.join(self.repo, "arcade_datos", "arcade.ini"), encoding="utf-8") as f:
            texto = f.read()
        self.assertIn("roms=%s;%s\n" % tuple(os.path.join(self.repo, c).replace(os.sep, "/") for c in ("vacía", "lejos")), texto)
        self.assertIn("j1_b1=Z\n", texto)
        r = self.arcade("--roms", "lejos;nada", "--lista", cwd=self.repo)
        self.assertEqual((r.returncode, r.stdout), (2, ""))
        self.assertIn("no existe la carpeta de ROM nada", r.stderr)
        self.assertIn("mentira      por preparar", self.arcade("--lista").stdout)

    # -- preparar y abrir

    def test_prepara_y_abre(self):
        r = self.arcade("mentiraj", "--codigo", "3", "--sin-sonido")
        self.assertEqual((r.returncode, r.stderr), (3, ""), r.stdout)
        self.assertEqual(self.abiertos(), [["mentiraj", self.carpeta_de_mentira(), "--set", "mentiraj", "--codigo", "3", "--sin-sonido"]])
        self.assertTrue(os.path.isdir(os.path.join(self.repo, "build", "juegos", "mentiraj")))
        self.assertIn("mentiraj     listo", self.arcade("--lista", "mentira").stdout)
        self.assertIn("mentira      por preparar", self.arcade("--lista", "mentira").stdout)

    def test_solo_recompila_si_algo_cambio(self):
        def preparar():
            r = self.arcade("--preparar", "mentira")
            self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
            self.assertIn("mentira: listo", r.stdout)
            with open(os.path.join(self.repo, "build", "juegos", "mentira", "arcade.log"), encoding="utf-8", errors="replace") as f:
                return f.read()
        self.assertIn("Building C object", preparar())
        self.assertIn("no work to do", preparar())
        escribir(os.path.join(self.repo, "juegos", "mentira", "juego.c"), JUEGO + "/* otro */\n")
        self.assertIn("Building C object", preparar())
        self.assertEqual(self.abiertos(), [])

    def test_compila_solo_lo_del_juego(self):
        """Las herramientas de un juego no hacen falta para jugar: si una no compila, el juego se abre igual."""
        self.juego("mentira", [("mentira", "Beta", [rom("a.bin", A)])], mas="add_executable(herramienta herramienta.c)")
        escribir(os.path.join(self.repo, "juegos", "mentira", "herramienta.c"), "no compila\n")
        r = self.arcade("mentira")
        self.assertEqual((r.returncode, len(self.abiertos())), (0, 1), r.stderr)

    def test_si_no_compila_dice_por_que(self):
        self.juego("mentira", [("mentira", "Beta", [rom("a.bin", A)])], fuente="int main(void) { return falta_esto; }\n")
        r = self.arcade("mentira")
        self.assertEqual(r.returncode, 1)
        self.assertIn("no se pudo preparar", r.stderr)
        self.assertIn("falta_esto", r.stderr)
        self.assertIn("build/juegos/mentira/arcade.log", r.stderr)
        self.juego("mentira", [("mentira", "Beta", [rom("a.bin", A)])], mas='message(FATAL_ERROR "no hay manera")')
        r = self.arcade("mentira")
        self.assertEqual(r.returncode, 1)
        self.assertIn("no hay manera", r.stderr)
        self.assertEqual(self.abiertos(), [])

    def test_sin_rom_no_prepara(self):
        r = self.arcade("otro")
        self.assertEqual(r.returncode, 1)
        self.assertIn("otro: no se encontraron las ROM", r.stderr)
        self.assertFalse(os.path.exists(os.path.join(self.repo, "build")))

    # -- la ventana

    def test_abrir_desde_la_lista(self):
        # el primero es «otro», que no tiene ROM: lo dice y no hace nada; el segundo se abre dos veces
        r = self.ventana(self.pasos("m_aceptar", "m_aba", "m_aceptar", "m_aceptar"), "--", "--codigo", "0")
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertRegex(r.stderr, r"^no se encontraron las ROM[^\n]*\n$")
        self.assertEqual(self.abiertos(), 2 * [["mentira", self.carpeta_de_mentira(), "--set", "mentira", "--codigo", "0"]])

    def test_elegir_la_version(self):
        r = self.ventana(self.pasos("m_aba", "m_der", "m_aba", "m_aceptar"), "--", "--codigo", "5")
        self.assertEqual([a[0] for a in self.abiertos()], ["mentiraj"], r.stderr)
        self.assertIn("se cerró con un error (código 5)", r.stderr)

    def test_cancelar(self):
        escribir(os.path.join(self.repo, "juegos", "mentira", "CMakeLists.txt"),
                 CMAKE % {"id": "mentira", "mas": LENTO} + "add_dependencies(mentira espera)\n")
        build = os.path.join(self.repo, "build", "juegos", "mentira")
        self.ventana("2 3 m_aba\n4 5 m_aceptar\n8 9 m_atras\n")
        self.assertEqual(self.abiertos(), [])
        self.assertTrue(os.path.isfile(os.path.join(build, "arcade.log")))
        time.sleep(3)                       # lo que tardaría CMake en acabar si siguiera por su cuenta
        self.assertFalse(os.path.exists(os.path.join(build, "build.ninja")))
        self.ventana("2 3 m_aba\n4 5 m_aceptar\n")
        self.assertEqual(len(self.abiertos()), 1)

    def test_cancelar_detiene_lo_que_lanzo_ninja(self):
        juego, build = (os.path.join(self.repo, x, "mentira") for x in ("juegos", os.path.join("build", "juegos")))
        rapido, latidos = os.path.join(juego, "rapido"), os.path.join(build, "latidos.txt")
        escribir(os.path.join(juego, "lento.py"), LATIDOS)
        escribir(os.path.join(juego, "CMakeLists.txt"), CMAKE % {"id": "mentira", "mas": CON_LATIDOS} + "add_dependencies(mentira espera)\n")
        escribir(rapido, "")
        self.assertEqual(self.arcade("--preparar", "mentira").returncode, 0)     # así, la siguiente vez CMake acaba enseguida
        os.remove(rapido)
        os.remove(os.path.join(build, "lento.txt"))
        self.ventana("2 3 m_aba\n4 5 m_aceptar\n300 301 m_atras\n")
        tamano = os.path.getsize(latidos)
        time.sleep(1)
        with open(latidos, encoding="utf-8") as f:
            texto = f.read()
        self.assertTrue(texto.startswith("."), "se canceló antes de que Ninja empezara")
        self.assertEqual((len(texto), texto.strip(".")), (tamano, ""))
        escribir(rapido, "")
        self.ventana("2 3 m_aba\n4 5 m_aceptar\n")
        self.assertEqual(len(self.abiertos()), 1)

    def test_si_no_compila_la_ventana_sigue(self):
        self.juego("mentira", [("mentira", "Beta", [rom("a.bin", A)])], fuente="int main(void) { return falta_esto; }\n")
        self.juego("tercero", [("tercero", "Gama", [rom("a.bin", A)])])
        escribir(os.path.join(self.roms, "tercero", "a.bin"), A)
        # Enter en el que falla, cualquier otra tecla no hace nada, Enter vuelve a la lista y se abre el de abajo
        r = self.ventana(self.pasos("m_aba", "m_aceptar", "m_aba", "m_aceptar", "m_aba", "m_aceptar"))
        self.assertIn("No se pudo preparar", r.stderr)
        self.assertEqual([a[0] for a in self.abiertos()], ["tercero"], r.stderr)

    def test_salir(self):
        # Esc lleva a «Salir» y otra vez Esc sale; si no saliera, el último paso abriría el juego
        self.ventana(self.pasos("m_atras", "m_atras", "m_aba", "m_aba", "m_aceptar"))
        self.assertEqual(self.abiertos(), [])
        self.ventana(self.pasos("m_atras", "m_aba", "m_aba", "m_aceptar"))
        self.assertEqual(len(self.abiertos()), 1)

    def test_quitar_una_carpeta(self):
        config = os.path.join(self.repo, "arcade_datos", "arcade.ini")
        escribir(config, "volumen=40\nj1_b1=Q\nroms=/no/existe;%s\n" % self.roms.replace(os.sep, "/"))
        self.assertIn("mentira      por preparar", self.arcade("--lista").stdout)
        self.ventana(self.pasos("m_arr", "m_arr", "m_aceptar", "m_aba", "m_aceptar"))
        with open(config, encoding="utf-8") as f:
            texto = f.read()
        self.assertIn("\nroms=/no/existe\n", texto)
        self.assertIn("volumen=40\n", texto)                # lo demás se conserva
        self.assertIn("j1_b1=Q\n", texto)
        self.assertIn("mentira      sin ROM", self.arcade("--lista").stdout)

    def test_lo_que_se_ve(self):
        foto = os.path.join(self.repo, "foto.ppm")

        def pixeles(guion, *mas):
            r = self.ventana(guion, "--foto", foto, *mas)
            self.assertEqual(r.returncode, 0, r.stderr)
            with open(foto, "rb") as f:
                _, medidas, _, datos = f.read().split(b"\n", 3)
            return medidas, datos
        medidas, lista = pixeles("")
        self.assertEqual(medidas, b"960 720")
        self.assertEqual(pixeles("", "--escala", "1")[0], b"480 360")
        self.assertGreater(len(set(re.findall(b"(?s)...", lista))), 5)
        self.assertNotEqual(pixeles(self.pasos("m_aba"))[1], lista)
        self.assertEqual(pixeles(self.pasos("m_aba", "m_arr"))[1], pixeles("")[1])

    def test_mal_uso(self):
        for args, codigo, dice in ((["--nada"], 2, "opción no válida: --nada"), (["--preparar"], 2, "uso:"),
                                   (["--lista", "a", "b"], 2, "uso:"), (["nadie"], 1, "no hay ningún set llamado nadie"),
                                   (["--verificar", "nadie"], 1, "no hay ningún set llamado nadie")):
            with self.subTest(args=args):
                r = self.arcade(*args)
                self.assertEqual((r.returncode, r.stdout), (codigo, ""))
                self.assertIn(dice, r.stderr)
        r = correr([self.exe, "--repo", self.tmp, "--lista"])
        self.assertEqual(r.returncode, 1)
        self.assertIn("--repo dice dónde está", r.stderr)


if __name__ == "__main__":
    unittest.main()
