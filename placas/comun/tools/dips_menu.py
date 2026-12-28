"""De los interruptores DIP de la ficha (tools/alta/dips.py), los que muestra el menú de la ventana, con sus nombres en español. Lo usa
sets_desde_ficha.py para escribir la tabla ArcadeDips de cada juego (placas/comun/src/arcade_maquina.h).

No salen en el menú:

  - los que MAME llama «Unused» o «Unknown», que no hacen nada que se sepa;
  - los que no están en un banco DSW: MAME cuelga de otros puertos el interruptor de prueba, que en la ventana es F2;
  - los que solo valen con el juego en modo de prueba (elegir nivel, cámara lenta...): son ayudas de depuración. En los sets que los tienen
    (willow, ghoulsu) tampoco sale el modo: con él, los mismos bits de las vidas o la dificultad pasan a ser esas ayudas y se encenderían
    solas;
  - los trucos: la invulnerabilidad y lo que MAME marca «(Cheat)». Aquí, por ahora, no hay trucos.

Un nombre que no esté en estas tablas sale como en MAME, y avisar() lo dice. El rótulo y su valor tienen que caber en una fila del menú.
"""
import re
import unicodedata
from collections import namedtuple

CABEN = 29      # letras entre el rótulo y el valor, en el panel más ancho (frontal/src/menu.c)

# El renglón de un interruptor; fabrica, sus bits de fábrica
Fila = namedtuple("Fila", "clave nombre banco mascara fabrica valores solo_si")

NOMBRES = {
    "2 Coins to Start, 1 to Continue": "Inicio 2 mon, seguir 1",
    "2 Players Game": "Duelo",
    "Allow Continue": "Se puede continuar",
    "Blanka special rapid multiple shots": "Ráfaga de Blanka",
    "Body Check": "Prueba del cuerpo",
    "Bonus Life": "Vida extra",
    "Bullet's Speed": "Velocidad de balas",
    "Cabinet": "Mueble",
    "Card Check": "Prueba de tarjetas",
    "Coin A": "Monedas A",
    "Coin B": "Monedas B",
    "Coin Slots": "Ranuras de moneda",
    "Coin slots": "Ranuras",
    "Coinage": "Monedas",
    "Credit Mode": "Modo de crédito",
    "Damage": "Daño",
    "Demo Sounds": "Sonido en atracción",
    "Difficulty": "Dificultad",
    "Difficulty 1": "Dificultad 1",
    "Difficulty 2": "Dificultad 2",
    "Difficulty Level (Enemy's Strength)": "Fuerza enemiga",
    "Difficulty Level (Player's Strength)": "Fuerza propia",
    "Difficulty Level 1": "Dificultad 1",
    "Difficulty Level 2": "Dificultad 2",
    "Enemy's attack frequency": "Ataques enemigos",
    "Enemy's attack power": "Fuerza enemiga",
    "Enemy's vitality and attacking power": "Fuerza enemiga",
    "First Pattern": "Primer laberinto",
    "Flip Screen": "Pantalla volteada",
    "Free Play": "Juego libre",
    "Freeze": "Congelar la imagen",
    "Game Mode": "Modo",
    "Game Speed": "Velocidad",
    "Game speed": "Velocidad",
    "Guile special rapid multiple shots": "Ráfaga de Guile",
    "Hurricane Kick": "Patada huracán",
    "Initial Vitality": "Vitalidad inicial",
    "Internal Diff. on Life Loss": "Dificultad al morir",
    "Ken special rapid multiple shots": "Ráfaga de Ken",
    "Level": "Nivel",
    "Level Up Timer": "Sube de nivel",
    "Life Bar": "Barra de vida",
    "Lives": "Vidas",
    "Max Stage": "Etapas",
    "Nando Speed": "Velocidad de Nando",
    "Play Mode": "Jugadores",
    "Player 1 Skin Tone": "Piel del jugador 1",
    "Player 2 Skin Tone": "Piel del jugador 2",
    "Player's vitality consumption": "Gasto de vida",
    "Players Skin Tone": "Piel de los dos",
    "Prize Mode": "Modo de premios",
    "Projectile Path": "Proyectiles",
    "Region": "Región",
    "Ryu special rapid multiple shots": "Ráfaga de Ryu",
    "Screen Stop": "Detener la imagen",
    "Service Mode": "Modo de prueba",
    "Shot Type": "Disparos",
    "Stage Magic Continue": "Conserva la magia",
    "Stage Select": "Elegir etapa",
    "Teleport Holes": "Túneles",
    "Throttle Game Speed": "Limitar velocidad",
    "Time": "Tiempo",
    "Time Limit": "Límite de tiempo",
    "Timer": "Reloj",
    "Turbo Mode": "Turbo",
    "Turbo Mode Enable": "Turbo",
    "Turbo Mode Switch 1 of 3": "Turbo 1 de 3",
    "Turbo Mode Switch 2 of 3": "Turbo 2 de 3",
    "Turbo Mode Switch 3 of 3": "Turbo 3 de 3",
    "Turbo Vs CPU": "Turbo contra CPU",
    "Vitality": "Vitalidad",
    "Vitality Packs": "Barras de vida",
    "Voice": "Voces",
    "Vs Play Mode": "Duelo",
}
VALORES = {
    "1 Credit/No Continue": "1 créd, sin seguir",
    "1 Game Match": "1 partida",
    "1, Common": "1 común",
    "2 Credits/Winner Continue": "2 créd, gana sigue",
    "2, Common": "2 comunes",
    "2, Individual": "2 separadas",
    "2 Coins to Start, 1 to Continue": "2 = 1, sigue 1",
    "3 (2 when continue)": "3 (2 al seguir)",
    "4 (3 when continue)": "4 (3 al seguir)",
    "3D wave shots slow-med-fast": "Ondas",
    "Above Average": "Largo",
    "America (Romstar license)": "América (Romstar)",
    "Average": "Medio",
    "Big": "Grande",
    "Biggest": "Muy grande",
    "Cocktail": "Mesa",
    "Darker": "Más oscura",
    "Default": "Normal",
    "Directional shots curve up or down": "Con curva",
    "Easier": "Más fácil",
    "Easiest": "Muy fácil",
    "Easy": "Fácil",
    "Europe": "Europa",
    "Every 2": "Cada 2",
    "Every 4": "Cada 4",
    "Extremely Fast": "Rapidísimo",
    "Extremely fast": "Rapidísimo",
    "Fast": "Rápido",
    "Free Play": "Juego libre",
    "Game": "Juego",
    "Hard": "Difícil",
    "Hard (Invalid)": "Difícil (no vale)",
    "Harder": "Más difícil",
    "Hardest": "Muy difícil",
    "High": "Alto",
    "Homing": "Dirigidos",
    "Lighter": "Más clara",
    "Low": "Bajo",
    "Maximum": "Máxima",
    "Medium": "Media",
    "Minimum": "Mínima",
    "More Quickly": "Muy rápido",
    "More Slowly": "Muy lento",
    "No": "No",
    "None": "Ninguna",
    "Normal": "Normal",
    "Not Used": "No",
    "Off": "No",
    "On": "Sí",
    "Quickly": "Rápido",
    "Short": "Corto",
    "Slow": "Lento",
    "Slowest": "Lentísimo",
    "Slowly": "Lento",
    "Small": "Pequeño",
    "Speed test mode": "Prueba",
    "Test": "Prueba",
    "Upright": "Vertical",
    "Upright 1 Player": "De un jugador",
    "Upright 2 Players": "De dos jugadores",
    "Used": "Sí",
    "Very Fast": "Muy rápido",
    "Very fast": "Muy rápido",
    "Very Slow": "Muy lento",
    "Very slow": "Muy lento",
    "Yes": "Sí",
    "Zigzag": "En zigzag",
}
# Los valores que llevan números: el primero que case
REGLAS = [(re.compile(patron), nuevo) for patron, nuevo in (
    (r"^(\d+) Coins?/(\d+) Credits? \(1 to continue\)$", r"\1 = \2 créd, sigue 1"),
    (r"^(\d+) Coins?/(\d+) Credits? (\d+)/(\d+)$", r"\1 = \2 créd, \3 = \4"),
    (r"^(\d+) Coins?/(\d+) Credits?$", r"\1 mon = \2 créd"),
    (r"^(\d+)C/(\d+)C, (\d+)C/(\d+)C$", r"\1 = \2, \3 = \4 créd"),
    (r"^A (\d+)/(\d+) B (\d+)/(\d+)$", r"A \1 = \2, B \3 = \4"),
    (r"^(\d+) Credits?$", r"\1 créd"),
    (r"^(\d+) Minutes$", r"\1 minutos"),
    (r"^(\d+) \(Easiest\)$", r"\1 (fácil)"),
    (r"^(\d+) \(Hardest\)$", r"\1 (difícil)"),
    (r"^(\d+) \(Normal\)$", r"\1 (normal)"),
    (r"^(\d+) Bars$", r"\1 barras"),
    (r"^(\d+) Games Match$", r"\1 partidas"),
    (r"^(\d\.\d) sec$", r"\1 s"),
    (r"^1 Players?$", r"1"),
    (r"^(\d+) Players$", r"\1"),
    (r"^Fixed (\d)$", r"Fijo \1"),
    (r"^Progressive (\d)$", r"Progresivo \1"),
    (r"^(\S+) [Oo]nly$", r"Solo \1"),
    (r"^(\S+) & (\S+) only$", r"\1 y \2"),
    (r"^(\S+), (\S+) (?:and|then) every (\S+)$", r"\1, \2, cada \3"),
    (r"^(\S+) and every (\S+)$", r"\1 y cada \2"),
    (r"^(\S+) (\S+) and (\S+)$", r"\1, \2, \3"),
    (r"^([\d.]+k) ([\d.]+k)$", r"\1 y \2"),
    (r"^-?[\d.]+[kK]?$", None),
)]

# Los que se llaman en femenino: «Velocidad: rápida»
FEMENINOS = {"Bullet's Speed", "Game Speed", "Game speed", "Nando Speed"}

NADA = {"Unused", "Unknown", "It needs to be High"}
MARCA_DE_TRUCO = "(Cheat)"
TRUCOS = {"Invulnerability", "Skip Screen"}


def valor_en_espanol(v, de=""):
    """El valor en español del interruptor que MAME llama `de`, o None si no se sabe."""
    if v in VALORES:
        return re.sub("(rápid|lent|ísim)o$", r"\1a", VALORES[v], flags=re.IGNORECASE) if de in FEMENINOS else VALORES[v]
    for patron, nuevo in REGLAS:
        if patron.match(v):
            return patron.sub(nuevo, v) if nuevo else v
    return None


def clave_de(nombre):
    """Con la que se pide en la línea de órdenes: «Sonido en atracción» es sonido_en_atraccion."""
    sin_acentos = unicodedata.normalize("NFD", nombre.lower())
    return re.sub(r"[^a-z0-9]+", "_", "".join(c for c in sin_acentos if not unicodedata.combining(c))).strip("_")


def bancos(dips):
    """Los bancos de esos interruptores, en el orden en que los cuenta la placa. Los que van con letra salen todos desde el DSWA: la placa los tiene
    aunque MAME solo nombre interruptores del DSWC (los de CPS1 con QSound), y el lugar en la lista es el del byte."""
    usados = sorted({d.banco for d in dips if d.banco.startswith("DSW")})
    if usados and re.fullmatch("DSW[A-Z]", usados[-1]):
        return ["DSW" + chr(c) for c in range(ord("A"), ord(usados[-1][-1]) + 1)]
    return usados


def elegidos(dips, de_f2=()):
    """Los [Dip] de un set que salen en el menú, sin los valores que son trucos. `de_f2` son los (banco, máscara) que ya mueve F2."""
    prueba = {(d.banco, d.mascara): bits for d in dips if d.nombre == "Game Mode" for bits, nombre, _ in d.valores if nombre == "Test"}
    ayudas = {d.solo_si[:2] for d in dips if d.solo_si and prueba.get(d.solo_si[:2]) == d.solo_si[2] and d.nombre not in NADA}
    res = []
    for d in dips:
        if not d.banco.startswith("DSW") or d.nombre in NADA or (d.banco, d.mascara) in de_f2 or (d.banco, d.mascara) in ayudas:
            continue
        if d.nombre in TRUCOS or MARCA_DE_TRUCO in d.nombre or (d.solo_si and prueba.get(d.solo_si[:2]) == d.solo_si[2]):
            continue
        res.append(d._replace(valores=tuple(v for v in d.valores if MARCA_DE_TRUCO not in v[1])))
    return res


def filas(dips, de_f2=()):
    """[Fila] del menú para los [Dip] de un set."""
    res = []
    for d in elegidos(dips, de_f2):
        fabrica = [bits for bits, _, f in d.valores if f]
        if len(fabrica) != 1:
            raise SystemExit("%s: no tiene un valor de fábrica" % d.nombre)
        nombre = NOMBRES.get(d.nombre, d.nombre)
        clave = clave_de(nombre)
        if any(f.clave == clave and not (f.solo_si and d.solo_si) for f in res):
            raise SystemExit("dos interruptores del mismo set se llaman «%s»: %s" % (nombre, d.nombre))
        valores = tuple((bits, valor_en_espanol(v, d.nombre) or v) for bits, v, _ in d.valores)
        res.append(Fila(clave, nombre, d.banco, d.mascara, fabrica[0], valores, d.solo_si))
    return res


def avisos(dips, de_f2=()):
    """Lo que no está traducido o no cabe en el menú, de los [Dip] de un set."""
    res = []
    for d in elegidos(dips, de_f2):
        res += ["sin traducir: %s" % x for x in [d.nombre] * (d.nombre not in NOMBRES) + [v for _, v, _ in d.valores if valor_en_espanol(v) is None]]
    for f in filas(dips, de_f2):
        res += ["no cabe en el menú: %s, %s" % (f.nombre, v) for _, v in f.valores if len(f.nombre) + len(v) > CABEN]
    return res
