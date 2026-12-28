"""Cómo se da de alta solo un juego de CPS1, para tools/alta/auto.py: qué lo mide y qué pruebas cierran cada compuerta.

  MEDIR        el programa que escribe <id>_juego.c midiendo en MAME
  COMPLETAR    el que rellena lo que ficha.md y README.md dejan POR COMPLETAR
  PRUEBAS      la carpeta de las pruebas
  COMPUERTAS   por cada una, sus pruebas y cuáles de ellas solo comparan con MAME: si fallan, el juego puede funcionar aunque no sea igual
  leve         si un fallo, por su texto, deja que el juego funcione
  entorno      las variables que piden las pruebas
"""
import collections
import os

PLACA = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MEDIR = os.path.join(PLACA, "tools", "medir_juego.py")
COMPLETAR = os.path.join(PLACA, "tools", "completar.py")
PRUEBAS = os.path.join(PLACA, "tests")
Compuerta = collections.namedtuple("Compuerta", "nombre pruebas contra_mame")

COMPUERTAS = [
    Compuerta("G1 CPU y ROM", ["test_cps1.ConRom"], ["test_regiones_iguales_a_las_de_mame"]),
    Compuerta("G2 Arranque", ["test_cps1.Arranque.test_la_es_contesta_como_la_de_mame",
                              "test_cps1.Arranque.test_el_arranque_es_igual_al_de_mame",
                              "test_cps1.Arranque.test_volver_a_encender_con_la_eeprom_guardada_es_como_en_mame"],
              ["test_la_es_contesta_como_la_de_mame", "test_el_arranque_es_igual_al_de_mame",
               "test_volver_a_encender_con_la_eeprom_guardada_es_como_en_mame"]),
    Compuerta("G3 Recompilación", ["test_cps1_recomp.ConRom.test_con_otras_semillas_no_queda_nada_al_interprete_y_nada_difiere",
                                   "test_cps1_recomp.ConRom.test_los_volcados_son_identicos_y_los_de_mame",
                                   "test_cps1_automaticos.Recompilado"],
              ["test_los_volcados_son_identicos_y_los_de_mame"]),
    # Una sola prueba compara las capturas y el audio de la misma corrida
    Compuerta("G4 Vídeo + G5 Sonido", ["test_cps1.Arranque.test_las_capturas_son_iguales_a_las_de_mame"],
              ["test_las_capturas_son_iguales_a_las_de_mame"]),
    Compuerta("G6 Partida", ["test_cps1_automaticos.SeJuega", "test_cps1_automaticos.ContraMame"], ["test_las_partidas_de_cada_set_son_las_de_mame"]),
    Compuerta("G7 Cierre", ["test_cps1_automaticos.Cierre"], []),
]


def es_automatico(juego):
    """¿Se puede medir sin pisar nada? Si sus perfiles son los de la plantilla o los escribió MEDIR; si los puso alguien a mano, no."""
    with open(os.path.join(PLACA, "..", "..", "juegos", juego, "src", juego + "_juego.c"), encoding="utf-8") as f:
        texto = f.read()
    return "Lo escribió placas/cps1/tools/medir_juego.py" in texto or texto.count("POR COMPLETAR") == 4


def leve(texto):
    """¿Falla solo porque una parte del programa la corre el intérprete? El código recompilado hizo lo mismo que él, cuadro a cuadro."""
    return ": sin diferencias en " in texto and "fuera del código generado): PENDIENTE" in texto


def entorno(juego, roms):
    return {"CPS1_JUEGOS": juego, "CPS1_ROMS": roms, "CPS1_LARGA": os.environ.get("CPS1_LARGA", "1")}
