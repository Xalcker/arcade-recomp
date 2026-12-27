"""Para probar contra MAME los interruptores DIP que muestra el menú de la ventana: qué partidas hacen falta para que cada valor de cada
interruptor salga al menos una vez, y cómo se le dicen a `<id>run` (--dip) y a MAME (su cfg).

Lo usan compuertas.py, para los juegos con placa propia, y placas/cps1/tests/test_cps1_interruptores.py.
"""
import os
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path.insert(0, os.path.join(RAIZ, "tools", "alta"))
sys.path.insert(0, os.path.join(RAIZ, "placas", "comun", "tools"))
import comun  # noqa: E402
import dips_menu  # noqa: E402

# Con estos cambiados no hay partida (la imagen se queda quieta o sale el menú de prueba): cada uno va solo, con lo demás de fábrica
SIN_PARTIDA = {"Freeze", "Game Mode", "Screen Stop", "Service Mode"}
# {juego: [((interruptor, valor), (interruptor, valor))]}: los que no van en la misma partida; cada uno sale en otras. Es una excepción
# aceptada por el usuario, con su explicación en la ficha del juego
NO_JUNTOS = {
    "1941": [(("Free Play", "On"), ("Coin A", "3 Coins/1 Credit"))],        # el juego se cae, también en MAME
}
CFG = '<?xml version="1.0"?>\n<mameconfig version="10"><system name="%s"><input>\n%s</input></system></mameconfig>\n'
PUERTO = '<port tag="%s" type="DIPSWITCH" mask="%d" defvalue="%d" value="%d" />\n'


class Partida:
    """Unos interruptores cambiados: [(Dip, bits)]. `sin_dueno` son los [Dip] que con ellos dejan de valer (la dificultad de ghouls en modo de
    prueba): MAME lee 0 en sus bits, así que en `<id>run` se ponen en 0."""

    def __init__(self, cambios, sin_dueno=()):
        self.cambios = cambios
        self.sin_dueno = sin_dueno

    def __str__(self):
        return ", ".join("%s: %s" % (d.nombre, next(v for b, v, _ in d.valores if b == bits)) for d, bits in self.cambios)

    @property
    def dip(self):
        """Lo que se le da a `<id>run --dip`."""
        return ",".join("%s:%02X:%02X" % (d.banco, d.mascara, bits) for d, bits in self.cambios + [(d, 0) for d in self.sin_dueno])

    @property
    def mame(self):
        """MAME_DIP: «puerto máscara de_fábrica valor», en hexadecimal, separados por comas."""
        return ",".join(":%s %02X %02X %02X" % (d.banco, d.mascara, de_fabrica(d), bits) for d, bits in self.cambios)


def de_fabrica(d):
    return next(b for b, _, f in d.valores if f)


def partidas(juego, set_=None):
    """[Partida] de un set (el padre si no se dice): juntas pasan por todos los valores del menú que no son los de fábrica."""
    with open(os.path.join(RAIZ, "juegos", juego, "ficha.md"), encoding="utf-8") as f:
        _, campos, _, _ = comun.parsear_ficha(f.read())
    todos = comun.dips.de_ficha(campos["Almacenamiento"]).get(set_ or juego, [])
    dips = dips_menu.elegidos(todos)
    # Lo que no sale en el menú se queda de fábrica, y con ello lo que depende de otro valor suyo no existe nunca (las monedas de snowbrosj)
    fijos = {(d.banco, d.mascara): de_fabrica(d) for d in todos if d not in dips and not d.solo_si}
    dips = [d for d in dips if not d.solo_si or fijos.get(d.solo_si[:2], d.solo_si[2]) == d.solo_si[2]]
    faltan = {(i, bits) for i, d in enumerate(dips) for bits, _, fabrica in d.valores if not fabrica}
    res = []
    for i, d in enumerate(dips):
        if d.nombre in SIN_PARTIDA:
            res += [Partida([(d, bits)], [o for o in todos if o.solo_si and o.solo_si[:2] == (d.banco, d.mascara) and o.solo_si[2] != bits])
                    for bits, _, fabrica in d.valores if not fabrica]
            faltan -= {(i, bits) for bits, _, _ in d.valores}
    vuelta = 0

    def valor(d, bits):
        return d.nombre, next(v for b, v, _ in d.valores if b == bits)

    while faltan:
        puestos = dict(fijos)
        puestos.update({(d.banco, d.mascara): de_fabrica(d) for d in dips if d.nombre in SIN_PARTIDA})
        cambios = []
        for i, d in sorted(enumerate(dips), key=lambda x: x[1].solo_si is not None):       # primero, los que no dependen de otro
            if d.nombre in SIN_PARTIDA or (d.solo_si and puestos.get(d.solo_si[:2]) != d.solo_si[2]):
                continue
            pendientes = [b for b, _, _ in d.valores if (i, b) in faltan]
            # Uno que falte o, si ya salieron todos, el que toque: así las mezclas cambian
            bits = pendientes[0] if pendientes else d.valores[(vuelta + i) % len(d.valores)][0]
            puesto = {valor(o, b) for o, b in cambios}
            if any(valor(d, bits) in par and puesto & set(par) for par in NO_JUNTOS.get(juego, ())):
                bits = de_fabrica(d)
            puestos[d.banco, d.mascara] = bits
            faltan.discard((i, bits))
            if bits != de_fabrica(d):
                cambios.append((d, bits))
        res.append(Partida(cambios))
        vuelta += 1
        if vuelta > 100:
            raise AssertionError("no se llega a estos valores: %s" % sorted((dips[i].nombre, b) for i, b in faltan))
    return res


def poner_en_mame(carpeta, set_, mame_dip):
    """Escribe el cfg con que MAME enciende con esos interruptores (Partida.mame), en la carpeta donde va a correr."""
    puertos = ""
    for uno in mame_dip.split(","):
        puerto, *numeros = uno.split()
        puertos += PUERTO % (puerto, *(int(x, 16) for x in numeros))
    os.makedirs(os.path.join(carpeta, "cfg"), exist_ok=True)
    with open(os.path.join(carpeta, "cfg", set_ + ".cfg"), "w", encoding="utf-8", newline="\n") as f:
        f.write(CFG % (set_, puertos))
