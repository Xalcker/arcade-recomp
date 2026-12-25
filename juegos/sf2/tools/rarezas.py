"""Lo que algunos hackeos y copias piratas de Street Fighter II hacen distinto al cargar sus archivos. Qué es cada rareza lo dice
placas/cps1/tools/regiones.py."""
RAREZAS = {
    "sf2ebbl": {"hermana": ("05.bin", "06.bin", "07.bin", "08.bin")},
    "sf2ebbl2": {"hermana": ("a-se235.bin", "b-se194.bin", "c-se005.bin", "d-se064.bin", "e-sf004.bin", "f-sf001.bin")},
    "sf2ebbl3": {"hermana": ("27010.06", "27010.09hi", "27010.09lo", "27010.11")},
    "sf2qp1": {"segunda_mitad": {"stfii-qkn-cps-17.33": 0xC0000, "stfii-qkn-cps-17.34": 0x40000}},
    "sf2qp2": {"segunda_mitad": {"qkn.33": 0xC0000, "qkn.34": 0x40000}},
    "sf2rk": {"hermana": True, "bits07": ("01 rk098", "02 rk037", "03 rk097", "04 rk033", "05 rk116", "06 rk077")},
    "sf2rules": {"hermana": True},
    "sf2stt": {"hermana": ("5.stt", "6.stt", "7.stt", "8.stt"),
               "mas_dos": ("stt-a", "stt-b", "stt-c", "stt-d", "stt-e", "stt-f")},
}
