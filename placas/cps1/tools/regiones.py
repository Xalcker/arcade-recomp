"""Cómo entran en sus regiones los archivos de los juegos de CPS1, para placas/comun/tools/sets_desde_ficha.py.

Lo normal se deduce de los desplazamientos. Lo que algunos hackeos y copias piratas hacen distinto lo dice cada juego en
juegos/<id>/tools/rarezas.py, set por set: RAREZAS = {set: {rareza: valor}}. Los archivos van por su nombre, en una tupla:

  hermana          gráficos cuya segunda mitad va a desp ^ 4 (la otra mitad de la línea de 8 bytes); True: todos
  mas_dos          gráficos cuya segunda mitad va dos bytes más allá
  cuartos          gráficos en cuartos: desp, desp + 4, desp + 0x200000 y desp + 0x200004
  bits07           gráficos con los bits 0 y 7 de cada byte cambiados
  de_otra_region   archivos de otra región con los que el driver arma parte de los gráficos: (archivo, desp de su primera mitad);
                   la segunda va 4 bytes después
  segunda_mitad    programa en mitades: {archivo: a qué dirección va la segunda}
  sin_intercambio  programa que MAME carga sin intercambiar los bytes (ROM_LOAD16_WORD)
  copias           archivos que quedan además en otra dirección: (archivo, desp)

Todo se midió contra las regiones que arma MAME 0.289 (placas/cps1/mame/volcar_regiones.lua), y las pruebas repiten la comparación.
"""
CABECERA = "cps1_load.h"
NOMBRE = "cps1_roms"
# El modo de cada archivo lo decide modo(), no esta tabla
REGIONES = {"maincpu": ("CPS1_REG_PROG", None), "gfx": ("CPS1_REG_GFX", None), "audiocpu": ("CPS1_REG_Z80", None),
            "oki": ("CPS1_REG_OKI", None), "qsound": ("CPS1_REG_VOCES", None), "qsound:dsp": ("CPS1_REG_DSP", None)}
DSP = 0x2000            # lo que se usa de la ROM del DSP (QSOUND_DSP_BYTES, nucleos/qsound/qsound.h)


def maquina(hz, giro, chips):
    """Las placas de CPS1 se distinguen por la de sonido, por el reloj del 68000 y por cómo va el monitor (placas/cps1/src/cps1_maquina.c)."""
    if "qsound" in chips:
        if (hz, giro) != (12000000, 0):
            raise SystemExit("la placa QSound solo está con el 68000 a 12 MHz y el monitor acostado")
        return "cps1_qsound"
    return "cps1_%dmhz%s" % (hz // 1000000, "_%d" % giro if giro else "")


def modo(rom, de_la_region, raro):
    """ROM_* de un archivo, según su región y los desplazamientos de sus vecinos."""
    desp = int(rom.offset or "0", 16)
    pareja = any(o.tam == rom.tam and int(o.offset or "0", 16) == desp ^ 1 for o in de_la_region)
    if rom.region == "maincpu":
        if pareja:
            return "ROM_BYTE"
        return "ROM_LINEAL" if rom.nombre in raro.get("sin_intercambio", ()) else "ROM_INTERCAMBIO"
    if rom.region == "gfx":
        return "ROM_BYTE64" if pareja else "ROM_PALABRA64"
    return "ROM_LINEAL"


def trozos(rom, raro):
    """[(desde, largo, desp)] de un archivo en su región."""
    desp = int(rom.offset or "0", 16)
    mitad = rom.tam // 2
    if rom.region == "qsound:dsp":
        return [(0, DSP, desp)]
    if rom.region == "audiocpu":
        # los primeros 32 KiB en su sitio y el resto 64 KiB más allá (ROM_CONTINUE)
        return [(0, 0x8000, desp), (0x8000, rom.tam - 0x8000, desp + 0x10000)]
    if rom.region == "gfx":
        hermana = raro.get("hermana", ())
        if hermana is True or rom.nombre in hermana:
            return [(0, mitad, desp), (mitad, mitad, desp ^ 4)]
        if rom.nombre in raro.get("mas_dos", ()):
            return [(0, mitad, desp), (mitad, mitad, desp + 2)]
        if rom.nombre in raro.get("cuartos", ()):
            cuarto = rom.tam // 4
            return [(k * cuarto, cuarto, desp + d) for k, d in enumerate((0, 4, 0x200000, 0x200004))]
    if rom.region == "maincpu" and rom.nombre in raro.get("segunda_mitad", {}):
        return [(0, mitad, desp), (mitad, mitad, raro["segunda_mitad"][rom.nombre])]
    return [(0, rom.tam, desp)]


def filas(roms, raro):
    """[(rom, región, modo, bits07, desde, largo, desp)] de un set, en el orden en que se aplican."""
    usadas = [r for r in roms if r.region in REGIONES and r.estado != "nodump"]
    res = []
    for r in usadas:
        vecinas = [o for o in usadas if o.region == r.region]
        cambia = 1 if r.nombre in raro.get("bits07", ()) else 0
        for desde, largo, desp in trozos(r, raro):
            res.append((r, r.region, modo(r, vecinas, raro), cambia, desde, largo, desp))
    por_nombre = {r.nombre: r for r in roms}
    for nombre, desp in raro.get("copias", ()):
        r = por_nombre[nombre]
        vecinas = [o for o in usadas if o.region == r.region]
        res.append((r, r.region, modo(r, vecinas, raro), 0, 0, r.tam, desp))
    for nombre, desp in raro.get("de_otra_region", ()):
        r = por_nombre[nombre]
        mitad = r.tam // 2
        res.append((r, "gfx", "ROM_PARES64", 0, 0, mitad, desp))
        res.append((r, "gfx", "ROM_PARES64", 0, mitad, mitad, desp + 4))
    return res
