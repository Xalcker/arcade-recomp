"""Cómo se da de alta solo un juego de la placa de Pac-Man, para tools/alta/auto.py: qué lo mide y qué pruebas cierran cada compuerta.

  MEDIR        el programa que escribe <id>_juego.c midiendo en MAME
  COMPLETAR    el que rellena lo que ficha.md y README.md dejan POR COMPLETAR
  PRUEBAS      la carpeta de las pruebas
  COMPUERTAS   por cada una, sus pruebas y cuáles de ellas solo comparan con MAME: si fallan, el juego puede funcionar aunque no sea igual
  leve         si un fallo, por su texto, deja que el juego funcione
  entorno      las variables que piden las pruebas

Las pruebas son las de cada compuerta (placas/comun/tests/compuertas.py), con el juego que diga PAC_JUEGO.
"""
import collections
import os

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MEDIR = os.path.join(PLACA, "tools", "medir_juego.py")
COMPLETAR = os.path.join(PLACA, "tools", "completar.py")
PRUEBAS = os.path.join(PLACA, "tests")
FIRMA = "Lo escribió placas/namco-pacman/tools/medir_juego.py"
Compuerta = collections.namedtuple("Compuerta", "nombre pruebas contra_mame")


def _compuerta(nombre, propias, contra_mame=()):
    return Compuerta(nombre, ["test_pac_automaticos.Automatico." + p for p in list(propias) + list(contra_mame)], list(contra_mame))


COMPUERTAS = [
    _compuerta("G1 CPU y ROM", ["test_g1_lo_que_se_usa_mal_o_no_tiene_rom_se_dice", "test_g1_las_pruebas_en_c_de_la_placa",
                                "test_g1_las_rom_de_cada_set_y_la_cpu_desde_el_reset"],
               ["test_g1_las_rom_y_las_lecturas_son_las_de_mame", "test_g1_las_demas_regiones_de_cada_clon_son_las_de_mame"]),
    # Una sola prueba compara el volcado y el audio de la misma corrida
    _compuerta("G2 Arranque + G5 Sonido", ["test_g2_cada_set_arranca_y_dos_corridas_dan_lo_mismo"],
               ["test_g2_y_g5_cada_set_corre_como_en_mame", "test_g2_las_irq_y_el_perro_guardian_caen_en_los_ciclos_de_mame",
                "test_g5_un_programa_que_escribe_al_azar_suena_como_en_mame"]),
    _compuerta("G3 Recompilación", ["test_g3_un_programa_inventado_corre_igual_recompilado",
                                    "test_g3_cada_set_recompilado_corre_como_el_interprete"]),
    _compuerta("G4 Vídeo", [], ["test_g4_las_capturas_de_cada_set_son_las_de_mame", "test_g4_un_fotograma_tras_otro_es_el_de_mame",
                                "test_g4_un_programa_que_escribe_al_azar_se_ve_como_en_mame"]),
    _compuerta("G6 Partida", ["test_g6_los_mandos_cambian_la_partida", "test_g6_cada_set_juega_una_partida_larga_sin_reinicios"],
               ["test_g6_las_partidas_son_las_de_mame", "test_g6_la_partida_larga_de_cada_set_es_la_de_mame",
                "test_g6_cada_valor_de_los_interruptores_es_como_en_mame"]),
    _compuerta("G7 Cierre", ["test_g7_el_driver_cumple_el_contrato", "test_g7_el_driver_guarda_y_carga_el_estado"]),
]


def es_automatico(juego):
    """¿Se puede medir sin pisar nada? Si sus perfiles son los de la plantilla o los escribió MEDIR; si los puso alguien a mano, no."""
    with open(os.path.join(PLACA, "..", "..", "juegos", juego, "src", juego + "_juego.c"), encoding="utf-8") as f:
        texto = f.read()
    return FIRMA in texto or texto.count("POR COMPLETAR") == 2


def leve(texto):
    """¿Falla solo porque una parte del programa la corre el intérprete? El código recompilado hizo lo mismo que él, cuadro a cuadro."""
    return "sin diferencias en " in texto and "fuera del código generado): PENDIENTE" in texto


def entorno(juego, roms):
    return {"PAC_JUEGO": juego, juego.upper() + "_ROMS": os.path.join(roms, juego)}
