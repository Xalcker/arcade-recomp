"""La descripción de cada juego del repo (su ArcadeMaquina y su tabla de sets, ya compiladas) es la de su ficha.md.

    python -m unittest discover -s placas/comun/tests -p "test_*.py"

No hacen falta ROM ni las placas; sí un compilador de C (clang, gcc o cc), y sin él se salta.
"""
import glob
import os
import re
import shutil
import subprocess
import tempfile
import unittest

import chasis
import comun
import sets_desde_ficha

AQUI = os.path.dirname(os.path.abspath(__file__))
# Lo que la placa hace a propósito distinto de MAME
ANCHO = {"simpsons": ("320", "288")}        # MAME da 320 columnas; las de los lados no se ven y la placa no las entrega
JUGADORES = {"simpsons2p2": ("4", "2")}     # ver juegos/simpsons/tools/regiones.py
# Lo que corre el planificador, como en MAME y como se midió: {nivel: (línea, quién suelta la IRQ)} y los segundos del perro guardián.
# Simpsons no tiene IRQ aquí porque su CPU no es un 68000
CPU, JUEGO = "la CPU la atiende", "el juego la reconoce"
CPS1 = ({2: (240, CPU)}, None)
KONAMI = ({4: (240, JUEGO)}, "3")
TIEMPO = {"sf2": CPS1, "sf2ce": CPS1, "sf2hf": CPS1, "sfzch": CPS1, "ffight": CPS1, "tmnt2": KONAMI, "ssriders": KONAMI,
          "snowbros": ({4: (32, JUEGO), 3: (128, JUEGO), 2: (240, JUEGO)}, "3"), "xmen": ({5: (0, CPU), 3: (240, CPU)}, "3"),
          "simpsons": ({}, None)}


def de_la_ficha(ruta):
    """(chips, imagen, líneas, sets) como los dice la ficha: [(etiqueta, Hz, nombre)], (ancho, alto, Hz), (las de un cuadro, la del
    vblank) y [FilaSet]."""
    with open(ruta, encoding="utf-8") as f:
        _, secciones, _, errores = comun.parsear_ficha(f.read())
    assert not errores, errores
    cpu, sonido = secciones["CPU principal"], secciones["CPU de sonido y chips"]
    modelo = re.search(r"^- Modelo según MAME: (.+) \(`(\w+)`\)\.", cpu, re.M)
    reloj = re.search(r"^- Reloj del dispositivo en MAME: (\d+) Hz\.", cpu, re.M)
    chips = [(modelo.group(2), reloj.group(1), modelo.group(1))]
    chips += [(e, hz, n) for n, e, hz in re.findall(r"^- (.+) \(`(\w+)`, (?:cpu|audio)\): (\d+) Hz\.", sonido, re.M)]
    imagen = re.search(r"^- Pantalla `\w+`: \w+, (\d+)x(\d+) visibles, rotación 0, ([\d.]+) Hz\.", secciones["Vídeo"], re.M).groups()
    lineas = re.search(r"^- Reloj de píxel \d+ Hz; total \d+x(\d+); .* vertical visible \d+ a (\d+)\.", secciones["Vídeo"], re.M)
    if not lineas:          # la pantalla que MAME describe por su frecuencia, escrita a mano (Snow Bros)
        lineas = re.search(r"^- Reloj de píxel: .* (\d+) líneas por cuadro .*el vblank empieza en la (\d+)", secciones["Vídeo"], re.M)
    sets, errores = comun.tabla_de_sets(secciones["Sets"])
    assert not errores, errores
    return chips, imagen, lineas.groups(), list(sets.values())


def del_programa(texto):
    """Lo mismo de lo que escribe arcade_describir, el id del juego y, como en TIEMPO, las IRQ y el perro guardián."""
    lineas = texto.splitlines()
    juego, *imagen = re.fullmatch(r"(\w+): imagen de (\d+)x(\d+), ([\d.]+) cuadros por segundo, audio a \d+ Hz", lineas[0]).groups()
    corte = next(i for i, li in enumerate(lineas) if re.fullmatch(r"\d+ sets:", li))
    chips = [m.groups() for m in (re.fullmatch(r"  (\S+) +(\d+) Hz  (.+)", li) for li in lineas[1:corte]) if m]
    pantalla = re.fullmatch(r"  (\d+) líneas por cuadro, vblank en la (\d+)", lineas[1 + len(chips)]).groups()
    irq, perro = {}, None
    for li in lineas[2 + len(chips):corte]:
        i, p = re.fullmatch(r"  IRQ de nivel ([1-7]) en la línea (\d+), hasta que (.+)", li), re.fullmatch(r"  perro guardián de ([\d.]+) s", li)
        assert (i or p) and perro is None, li
        if i:
            irq[int(i.group(1))] = int(i.group(2)), i.group(3)
        else:
            perro = p.group(1)
    sets = [re.fullmatch(r"  (\S+) +(\S+) +(\S+) +jugadores: (\d+)  botones: (\d+)  (.+)", li).groups() for li in lineas[corte + 1:]]
    assert lineas[corte] == "%d sets:" % len(sets), lineas[corte]
    return juego, chips, tuple(imagen), pantalla, (irq, perro), sets


class Describir(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cls.cc:
            raise unittest.SkipTest("sin compilador de C")

    def describir(self, juego, placa):
        carpetas = [os.path.join(chasis.RAIZ, "juegos", juego, "src"), os.path.join(os.path.dirname(os.path.dirname(placa.__file__)), "src")]
        maquina = sorted({r for c in carpetas for r in glob.glob(os.path.join(c, "*_maquina.c"))})
        self.assertEqual(len(maquina), 1, "una máquina por placa")
        tabla = os.path.join(carpetas[0], getattr(placa, "ARCHIVO", "%s_sets.c").replace("%s", juego))
        nombre = placa.NOMBRE.replace("%s", juego)
        with tempfile.TemporaryDirectory() as d:
            exe = os.path.join(d, "describir" + (".exe" if os.name == "nt" else ""))
            cmd = [self.cc, "-std=c99", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS", "-DTABLA=" + nombre]
            for i in carpetas + chasis.INCLUIR + glob.glob(os.path.join(chasis.NUCLEOS, "*", "")):
                cmd += ["-I", i.rstrip("\\/")]
            fuentes = [os.path.join(AQUI, "describir.c"), os.path.join(chasis.COMUN, "src", "arcade_maquina.c"), maquina[0], tabla]
            c = subprocess.run(cmd + ["-o", exe] + fuentes, capture_output=True, encoding="utf-8", errors="replace")
            self.assertEqual(c.returncode, 0, c.stderr)
            return subprocess.run([exe], capture_output=True, encoding="utf-8", check=True).stdout

    def test_cada_juego_es_el_de_su_ficha(self):
        placas = sets_desde_ficha.placas()
        self.assertGreater(len(placas), 9)
        for juego, placa in sorted(placas.items()):
            with self.subTest(juego=juego):
                chips, (ancho, alto, hz), lineas, sets = de_la_ficha(os.path.join(chasis.RAIZ, "juegos", juego, "ficha.md"))
                de_mame, nuestro = ANCHO.get(juego, (ancho, ancho))
                self.assertEqual(ancho, de_mame)
                filas = []
                for s in sets:
                    mame, placa_ = JUGADORES.get(s.set, (s.jugadores, s.jugadores))
                    self.assertEqual(s.jugadores, mame, s.set)
                    filas.append((s.set, s.padre or "-", s.anio, placa_, s.botones, "%s, %s" % (s.titulo, s.fabricante)))
                id_, chips_c, imagen_c, lineas_c, tiempo_c, sets_c = del_programa(self.describir(juego, placa))
                self.assertEqual(id_, juego)
                self.assertEqual(chips_c, chips)
                self.assertEqual(imagen_c, (nuestro, alto, hz))
                self.assertEqual(lineas_c, lineas)
                self.assertEqual(tiempo_c, TIEMPO[juego])
                self.assertEqual([re.sub(r" \(incompleto: MAME no tiene todas sus ROM\)$", "", x) if isinstance(x, str) else x
                                  for fila in sets_c for x in fila], [x for fila in filas for x in fila])


if __name__ == "__main__":
    unittest.main()
