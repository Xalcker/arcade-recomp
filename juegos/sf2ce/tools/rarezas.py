"""Lo que algunos hackeos y copias piratas de Street Fighter II' Champion Edition hacen distinto al cargar sus archivos. Qué es cada
rareza lo dice placas/cps1/tools/regiones.py."""
RAREZAS = {
    "sf2amf": {"hermana": True},
    "sf2amf2": {"hermana": True},
    "sf2bhh": {"segunda_mitad": {"23": 0xC0000, "22": 0x40000}},
    "sf2dkot2": {"copias": (("turboii.22", 0x200000), ("turboii.23", 0x280000))},
    "sf2m6": {"hermana": True},
    "sf2m8": {"hermana": ("yyc-6.1", "yyc-7.10", "yyc-8.9", "yyc-9.8"),
              "cuartos": ("yyc-a", "yyc-b", "yyc-c", "yyc-d"),
              "de_otra_region": (("yyc-e", 0x400000), ("yyc-f", 0x400001))},
    "sf2rb": {"sin_intercambio": ("sf2d__23.rom", "sf2d__22.rom")},
    "sf2re": {"hermana": True},
    "sf2reda": {"segunda_mitad": {"stf champ wave rom 21.6f": 0xC0000, "stf champ wave rom 23.8f": 0x140000,
                                  "stf champ wave rom 22.7f": 0x40000}},
    "sf2yyc": {"copias": (("b11.rom", 0x140000), ("b13.rom", 0x140001))},
}
