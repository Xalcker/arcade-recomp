#!/usr/bin/env python3
"""Genera la ficha de un juego (G0) desde `mame -listxml`.

    python tools/alta/ficha_desde_mame.py SET [--clones todos|a,b,c] [--mame RUTA | --xml ARCHIVO]
                                          [--carpeta juegos | -o ARCHIVO] [--forzar]

Lo que MAME sabe (sets con CRC y SHA-1, CPU y chips con su reloj, pantalla, entradas, DIP) sale solo. Lo que MAME no sabe
(mapa de memoria, IRQ, regiones del oráculo, procedencia) queda marcado con POR COMPLETAR para rellenarlo a mano. Para un juego nuevo,
nuevo_juego.py hace esto y además su esqueleto. Con --carpeta escribe juegos/<id>/ficha.md y juegos/<id>/ESTADO.md. Nunca pisa un archivo que ya existe (usa --forzar).
Solo biblioteca estándar; Python 3.8 o posterior. Flujo completo: docs/ALTA-JUEGO.md.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import comun  # noqa: E402
from comun import ENCABEZADO_ROMS, PENDIENTE, ErrorHerramienta  # noqa: E402

# Dispositivos que MAME lista siempre y que no aportan a la ficha.
_GENERICOS = {"screen", "palette", "speaker", "watchdog", "gfxdecode"}
_ALMACEN = ("eeprom", "er59", "93c", "nvram", "x2404", "at28")


def _hz(valor):
    return "%s Hz" % valor if valor else "sin reloj"


def _seccion_sets(maquinas, padre):
    filas = []
    p = next(m for m in maquinas if m.nombre == padre)
    filas.append("Padre: %s — %s (%s, %s)." % (p.nombre, p.descripcion, p.anio or "?", p.fabricante or "?"))
    filas.append("Driver en MAME: `%s` (estado `%s`)." % (p.driver or "?", p.estado_driver or "?"))
    filas.append("")
    todas = [p] + [x for x in maquinas if x.nombre != padre]
    filas.extend(comun.ENCABEZADO_SETS)
    filas.extend(comun.escribir_fila_set(comun.fila_de_set(m)) for m in todas)
    filas.append("")
    for m in todas:
        if m.nombre == padre:
            filas.append("### %s (padre)" % m.nombre)
        else:
            filas.append("### %s (clon de %s)" % (m.nombre, m.cloneof or padre))
            if m.descripcion:
                filas.append("")
                filas.append(m.descripcion)
        filas.append("")
        filas.extend(ENCABEZADO_ROMS)
        filas.extend(comun._fila_rom(r) for r in m.roms)
        filas.append("")
    return "\n".join(filas).rstrip()


def _cpu_principal(p):
    principal = comun.cpu_principal(p)
    filas = []
    if principal:
        filas.append("- Modelo según MAME: %s (`%s`)." % (principal.nombre, principal.tag))
        filas.append("- Reloj del dispositivo en MAME: %s. Puede ser un múltiplo del reloj efectivo del bus." % _hz(principal.reloj))
    else:
        filas.append("- MAME no lista ninguna CPU: %s." % PENDIENTE)
    filas.append("- Reloj efectivo del bus: %s." % PENDIENTE)
    filas.append("- Mapa de memoria (ROM, RAM, E/S y chips, con direcciones): %s." % PENDIENTE)
    filas.append("- Vector y nivel de la IRQ de vídeo: %s." % PENDIENTE)
    return "\n".join(filas), principal


def _sonido_y_chips(p):
    filas = []
    for c in comun.otros_chips(p):
        filas.append("- %s (`%s`, %s): %s." % (c.nombre, c.tag, c.tipo, _hz(c.reloj)))
    otros = [d for d in p.devices if d not in _GENERICOS]
    if otros:
        filas.append("- Dispositivos según MAME: %s." % ", ".join("`%s`" % d for d in otros))
    filas.append("- Mapa de memoria de la CPU de sonido y de los chips: %s." % PENDIENTE)
    return "\n".join(filas)


def _video(p):
    filas = []
    for d in p.displays:
        filas.append(
            "- Pantalla `%s`: %s, %sx%s visibles, rotación %s, %s Hz." % (d.tag, d.tipo, d.width, d.height, d.rotate, d.refresh)
        )
        if d.pixclock:
            filas.append(
                "- Reloj de píxel %s Hz; total %sx%s; horizontal visible %s a %s, vertical visible %s a %s."
                % (d.pixclock, d.htotal, d.vtotal, d.hbend, d.hbstart, d.vbend, d.vbstart)
            )
        else:
            filas.append("- Reloj de píxel: MAME no lo declara (define la pantalla por su frecuencia y su tamaño). %s: «N líneas por "
                         "cuadro (cómo se midió); el vblank empieza en la M»." % PENDIENTE)
    if not p.displays:
        filas.append("- MAME no lista pantalla: %s." % PENDIENTE)
    filas.append("- Línea en la que se pide la IRQ de vídeo: %s." % PENDIENTE)
    filas.append("- Las IRQ y el perro guardián, una línea por cada uno, como los escribe `%srun --describir`: %s. «- IRQ de nivel 4 en la "
                 "línea 240, hasta que la CPU la atiende.» (o «hasta que el juego la reconoce.»; sin línea fija, «- IRQ de nivel 2, que pide "
                 "un chip de la placa.») y «- Perro guardián de 3 s.» (o «de 16 "
                 "cuadros.», o «- Sin perro guardián.»)." % (p.nombre, PENDIENTE))
    return "\n".join(filas)


def _almacenamiento(p):
    filas = []
    almacen = [d for d in p.devices if any(k in d.lower() for k in _ALMACEN)]
    if almacen:
        filas.append("- Según MAME: %s." % ", ".join("`%s`" % d for d in almacen))
    else:
        filas.append("- Sin EEPROM ni NVRAM según MAME.")
    imagen = [r.nombre for r in p.roms if r.region.lower() in ("eeprom", "nvram") or r.nombre.endswith(".nv")]
    if imagen:
        filas.append("- Imagen de fábrica que trae el set: %s." % ", ".join("`%s`" % n for n in imagen))
    else:
        filas.append("- Imagen de fábrica: %s (el set no trae ninguna)." % PENDIENTE)
    if p.dips:
        filas.append("- Interruptores DIP:")
        for nombre, defecto in p.dips:
            filas.append("  - %s (por omisión: %s)" % (nombre, defecto or "?"))
    else:
        filas.append("- Interruptores DIP: ninguno según MAME (los ajustes viven en la EEPROM o no existen).")
    return "\n".join(filas)


def _entradas(p):
    filas = []
    e = p.input
    if e is None:
        filas.append("- MAME no lista entradas: %s." % PENDIENTE)
    else:
        filas.append(
            "- Jugadores: %s; monedas: %s; servicio: %s." % (e.jugadores or "?", e.monedas or "?", "sí" if e.servicio == "yes" else "no")
        )
        resumen = {}
        for tipo, jugador, botones, vias in e.controles:
            clave = (tipo, botones, vias)
            resumen.setdefault(clave, []).append(jugador)
        for (tipo, botones, vias), jugadores in resumen.items():
            filas.append(
                "- Control `%s`%s%s: jugadores %s."
                % (tipo, ", %s vías" % vias if vias else "", ", %s botones" % botones if botones else "", ", ".join(jugadores))
            )
    filas.append("- Entrada de prueba del oráculo (moneda, start, botones y en qué cuadro): %s." % PENDIENTE)
    return "\n".join(filas)


def _procedencia(p, principal):
    filas = ["| Componente | Origen | Licencia | Versión fijada |", "|---|---|---|---|"]
    if principal:
        filas.append("| CPU principal (%s) | %s | %s | %s |" % (principal.nombre, PENDIENTE, PENDIENTE, PENDIENTE))
    for c in comun.otros_chips(p):
        filas.append("| %s | %s | %s | %s |" % (c.nombre, PENDIENTE, PENDIENTE, PENDIENTE))
    filas.append("| Chips de vídeo y de E/S | %s | %s | %s |" % (PENDIENTE, PENDIENTE, PENDIENTE))
    filas.append("| Cargador de sets y EEPROM | %s | %s | %s |" % (PENDIENTE, PENDIENTE, PENDIENTE))
    return "\n".join(filas)


def generar_ficha(version, maquinas, padre):
    p = next(m for m in maquinas if m.nombre == padre)
    cpu, principal = _cpu_principal(p)
    campos = {
        "id": padre,
        "Sets": _seccion_sets(maquinas, padre),
        "CPU principal": cpu,
        "CPU de sonido y chips": _sonido_y_chips(p),
        "Vídeo": _video(p),
        "Almacenamiento": _almacenamiento(p),
        "Entradas": _entradas(p),
        "Cuadro del oráculo": "- IRQ de la CPU principal que cuenta como cuadro: %s.\n"
        "- Punto de muestra (el contexto ya apilado, antes de la primera instrucción del manejador): %s." % (PENDIENTE, PENDIENTE),
        "Regiones del oráculo": "Una línea por región, con el formato de `# region` del volcado: `- nombre fuente dirección tamaño` "
        "(hexadecimal).\nDebe haber una región sin la cima de la pila (nombre terminado en `_sin_pila`) o una línea "
        "`Sin pila: no aplica porque …`.\nSi la pila queda en medio de la RAM, un tramo por cada lado "
        "(por ejemplo `ram_baja_sin_pila` y `ram_alta_sin_pila`); anota aquí el rango de cada pila.\n\n- %s" % PENDIENTE,
        "Procedencia": _procedencia(p, principal),
    }
    partes = [
        "# Ficha: %s" % padre,
        "",
        "Datos de MAME %s (`mame -listxml`), generados con `tools/alta/ficha_desde_mame.py`. "
        "Lo marcado con %s se rellena a mano; `tools/alta/validar_juego.py` dice qué falta." % (version, PENDIENTE),
    ]
    for nombre, _ in comun.CAMPOS:
        partes += ["", "## %s" % nombre, "", campos[nombre]]
    return "\n".join(partes) + "\n"


def _firma_hw(m):
    """Lo que identifica el hardware de una máquina: driver y chips con su reloj."""
    return (m.driver, tuple(sorted((c.nombre, c.reloj) for c in m.chips)))


def mismo_hardware(padre, clon):
    return _firma_hw(padre) == _firma_hw(clon)


def elegir_clones(padre, clones, pedido):
    """Clones que entran: 'todos' = los del mismo hardware que el padre (sin bootlegs con otros chips); o una lista."""
    if not pedido:
        return []
    if pedido == "todos":
        return [c.nombre for c in clones if mismo_hardware(padre, c)]
    nombres = [n for n in pedido.split(",") if n]
    desconocidos = [n for n in nombres if n not in {c.nombre for c in clones}]
    if desconocidos:
        raise ErrorHerramienta("no son clones de %s según MAME: %s" % (padre.nombre, ", ".join(desconocidos)))
    return nombres


def opciones_de_mame(ap):
    """Las opciones que dicen de dónde salen los datos, también para nuevo_juego.py."""
    ap.add_argument("set", help="nombre del set padre en MAME, por ejemplo ssriders")
    ap.add_argument("--clones", help="`todos` (los del mismo hardware que el padre) o una lista separada por comas")
    ap.add_argument("--mame", help="ruta del ejecutable de MAME (o variable MAME_EXE, o `mame` en el PATH)")
    ap.add_argument("--xml", help="usa un archivo guardado de `mame -listxml` en vez de ejecutar MAME")


def leer_de_mame(args):
    """(versión de MAME, [Maquina]) con el padre primero y los clones que se pidieron. Dice en stderr qué otros hay."""
    if args.xml:
        with open(args.xml, encoding="utf-8", errors="replace") as f:
            version, maquinas = comun.leer_xml(f.read())
    else:
        mame = comun.encontrar_mame(args.mame)
        # primero el padre, para saber los clones disponibles
        version, maquinas = comun.leer_xml(comun.mame_listxml(mame, [args.set]))
        clones = comun.mame_clones(mame, args.set)
        if clones:
            _, maquinas = comun.leer_xml(comun.mame_listxml(mame, [args.set] + clones))
    padre = next((m for m in maquinas if m.nombre == args.set), None)
    if padre is None:
        raise ErrorHerramienta("el set %s no está en los datos de MAME" % args.set)
    if padre.cloneof:
        raise ErrorHerramienta("%s es un clon de %s: el alta se hace con el padre" % (args.set, padre.cloneof))
    disponibles = [m for m in maquinas if m.nombre != args.set]
    elegidos = elegir_clones(padre, disponibles, args.clones)
    if disponibles and not args.clones:
        otros = ", ".join(c.nombre + ("" if mismo_hardware(padre, c) else " (otro hardware: no entra con `todos`)") for c in disponibles)
        print("Clones disponibles (usa --clones para elegir): %s" % otros, file=sys.stderr)
    return version, [padre] + [m for m in disponibles if m.nombre in elegidos]


def main(argv=None):
    comun.configurar_salida()
    ap = argparse.ArgumentParser(description="Genera la ficha (G0) de un juego desde `mame -listxml`.")
    opciones_de_mame(ap)
    ap.add_argument("--carpeta", help="escribe CARPETA/<id>/ficha.md y CARPETA/<id>/ESTADO.md")
    ap.add_argument("-o", "--salida", help="escribe solo la ficha en este archivo (por omisión, la salida estándar)")
    ap.add_argument("--forzar", action="store_true", help="permite pisar archivos que ya existen")
    args = ap.parse_args(argv)
    try:
        if args.carpeta and args.salida:
            raise ErrorHerramienta("usa --carpeta o -o, no los dos")
        version, elegidas = leer_de_mame(args)
        texto = generar_ficha(version, elegidas, args.set)
        if args.carpeta:
            destino = os.path.join(args.carpeta, args.set)
            ficha, estado = os.path.join(destino, "ficha.md"), os.path.join(destino, "ESTADO.md")
            for ruta in (ficha, estado):
                if os.path.exists(ruta) and not args.forzar:
                    raise ErrorHerramienta("%s ya existe; usa --forzar si de verdad quieres pisarlo" % ruta)
            os.makedirs(destino, exist_ok=True)
            with open(ficha, "w", encoding="utf-8", newline="\n") as f:
                f.write(texto)
            with open(estado, "w", encoding="utf-8", newline="\n") as f:
                f.write(comun.plantilla_estado(args.set))
            print("escrito %s y %s" % (ficha, estado))
        elif args.salida:
            if os.path.exists(args.salida) and not args.forzar:
                raise ErrorHerramienta("%s ya existe; usa --forzar si de verdad quieres pisarlo" % args.salida)
            with open(args.salida, "w", encoding="utf-8", newline="\n") as f:
                f.write(texto)
            print("escrito %s" % args.salida)
        else:
            sys.stdout.write(texto)
    except ErrorHerramienta as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    except OSError as e:
        print("error: %s" % e, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
