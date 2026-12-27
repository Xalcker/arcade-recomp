"""Pruebas de G3, G6 y G7 de los juegos de CPS1 que se dieron de alta solos (tools/alta/auto.py): los que tienen sus perfiles escritos
por placas/cps1/tools/medir_juego.py. Son las mismas para todos y no saben nada de ninguno.

    python -m unittest discover -s placas/cps1/tests -p "test_cps1_automaticos.py"

De un juego que nadie ha mirado no se sabe qué byte de la RAM dice que se pasó un nivel. En su lugar se pide:

  - que se esté jugando: con otra semilla, que solo cambia los mandos y no la moneda ni Start, la imagen es otra;
  - que cada set, con las dos entradas que hay (`--pelear` y `--avanzar`), dé el volcado, el audio y las capturas de MAME;
  - que su código recompilado juegue igual que el intérprete con una semilla que el recompilador no vio, sin dejarle ninguna instrucción.

  CPS1_ROMS, MAME_EXE, MAME_ROMPATH, MAME_GUARDADO y CPS1_JUEGOS, como en test_cps1.py
  CPS1_CUADROS_PARTIDA  fotogramas de cada partida contra MAME (3600)
  CPS1_LARGA     1 = las del set padre son de 36 000 fotogramas, como las de los juegos hechos a mano. Con ella se cierra G6
"""
import concurrent.futures
import os
import tempfile
import unittest

import test_cps1 as placa
import test_cps1_partida as partida
import test_cps1_recomp as recomp

AUTOMATICOS = [j for j in placa.juegos_en(6) if placa.medido(j)]
MODOS = ("pelear", "avanzar")
OTRA = 5                # la semilla que no vio nadie: ni MAME ni el recompilador
CADA = 100              # fotogramas entre las capturas con que se ve si se juega
SE_JUEGA = 0.25         # qué parte de ellas tiene que cambiar con los mandos


def jugadores_de(juego):
    """{set: cuántos juegan en las pruebas}: los que tenga, y dos como mucho."""
    with open(os.path.join(placa.RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, campos, _, _ = placa.comun.parsear_ficha(f.read())
    return {s: min(2, int(f.jugadores)) for s, f in placa.comun.tabla_de_sets(campos["Sets"])[0].items()}


class SeJuega(partida.Base):
    juegos = AUTOMATICOS

    def test_los_mandos_cambian_la_partida(self):
        def capturas(juego, s, modo, semilla, carpeta):
            os.mkdir(carpeta)
            r = self.jugar(juego, s, 6000, "--jugadores", str(jugadores_de(juego)[s]), "--png", carpeta, "--cada", str(CADA),
                           semilla=semilla, entrada=modo)
            if r.returncode:
                raise AssertionError(r.stdout + r.stderr)
            res = {}
            for n in sorted(os.listdir(carpeta)):
                with open(os.path.join(carpeta, n), "rb") as f:
                    res[n] = f.read()
            return res

        def uno(juego, s):
            cambian = {}
            for modo in MODOS:
                with tempfile.TemporaryDirectory() as d:
                    try:
                        a, b = (capturas(juego, s, modo, semilla, os.path.join(d, str(semilla))) for semilla in (1, OTRA))
                    except AssertionError as e:
                        return str(e)
                cambian[modo] = sum(a[n] != b[n] for n in a) / len(a)
            return "" if max(cambian.values()) >= SE_JUEGA else "los mandos casi no cambian la imagen: %s" % cambian

        for s, falla in self.por_set(uno, self.sets).items():
            with self.subTest(set=s):
                if falla:
                    self.fail(falla)


class ContraMame(partida.Comparador):
    juegos = AUTOMATICOS

    def test_las_partidas_de_cada_set_son_las_de_mame(self):
        cortos = int(os.environ.get("CPS1_CUADROS_PARTIDA", "3600"))

        def fotogramas(juego, s):
            return partida.LARGA if s == juego and os.environ.get("CPS1_LARGA") == "1" else cortos

        for modo in MODOS:
            res = self.por_set(lambda j, s: self.comparar(j, s, fotogramas(j, s), jugadores_de(j)[s], capturas=True, modo=modo), self.sets)
            for s, falla in res.items():
                with self.subTest(set=s, modo=modo):
                    if falla:
                        self.fail(falla)


class Recompilado(partida.Base):
    juegos = AUTOMATICOS

    def test_cada_set_recompilado_juega_como_el_interprete(self):
        cc = placa.compilador()
        generadores = {j: recomp.construir_recomp(cc, self.dir.name, j) for j in self.juegos}

        def uno(juego, s):
            carpeta, n = os.path.join(self.roms, juego), str(jugadores_de(juego)[s])
            with tempfile.TemporaryDirectory(dir=self.dir.name) as t:
                gen, trazas = os.path.join(t, "gen"), []
                for modo in ((), ("--pelear", "--jugadores", n), ("--avanzar", "--jugadores", n)):
                    trazas.append(os.path.join(t, "%d.trace" % len(trazas)))
                    r = placa.ejecutar([self.correr[juego], carpeta, "--set", s, "--frames", str(recomp.PARTIDA), "--trace", trazas[-1]] +
                                       list(modo), timeout=1200)
                    if r.returncode:
                        return r.stdout + r.stderr
                r = placa.ejecutar([generadores[juego], carpeta, "--set", s, "-o", gen] + [x for f in trazas for x in ("--trace", f)])
                if r.returncode:
                    return r.stdout + r.stderr
                exe = recomp.construir_run(cc, gen, juego, os.path.join(t, s + recomp.EXT), s)
                for modo in MODOS:
                    r = placa.ejecutar([exe, carpeta, "--set", s, "--mode", "validate", "--frames", str(recomp.PARTIDA), "--" + modo,
                                        "--jugadores", n, "--seed", str(OTRA)], timeout=1200)
                    iguales = "sin diferencias en %d fotogramas" % recomp.PARTIDA in r.stdout
                    if r.returncode or not iguales or recomp.OK_G3 not in r.stdout:
                        return "%s: %s" % (modo, (r.stdout + r.stderr)[-1500:])
            return ""

        with concurrent.futures.ThreadPoolExecutor(max(1, (os.cpu_count() or 4) // 4)) as hilos:
            for (_, s), falla in zip(self.sets, hilos.map(lambda par: uno(*par), self.sets)):
                with self.subTest(set=s):
                    if falla:
                        self.fail(falla)


class Cierre(partida.Cierre):
    juegos = AUTOMATICOS


if __name__ == "__main__":
    unittest.main()
