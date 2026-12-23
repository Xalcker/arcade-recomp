"""Comprueba nucleos/m68k_irq: que la cabecera sale de los datos y que la función en C da los puntos conocidos.

    python -m unittest discover -s nucleos/m68k_irq -p "test_*.py"
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
import gen_irq_tabla  # noqa: E402

# (opcode, ciclos, punto esperado), escritos a mano mirando el microcódigo que resumen: no se leen de la tabla
CASOS = (
    (0x4E71, 4, 0),         # NOP: su única lectura es la de la palabra siguiente; no hay acceso antes
    (0x7000, 4, 0),         # MOVEQ: igual
    (0x0000, 8, 4),         # ORI.B #,D0: dos lecturas; decide al terminar la primera
    (0x0010, 16, 12),       # ORI.B #,(A0): lee-modifica-escribe; decide antes de escribir
    (0x5C8F, 8, 4),         # ADDQ.L #6,A7
    (0x6000, 10, 6),        # BRA.W
    (0x6000, 12, 8),        # Bcc.W que no salta
    (0x6002, 10, 6),        # BRA.S
    (0x6002, 8, 0),         # Bcc.B que no salta
    (0x4E70, 132, 0),       # RESET, con una duración que la tabla no tiene
    (0x5C8F, 40, 36),       # una duración que la tabla no tiene: la última lectura
)

PRINCIPAL = r"""
#include <stdio.h>
#include <stdlib.h>
#include "m68k_irq.h"
int main(int argc, char **argv)
{
    for (int i = 1; i + 1 < argc; i += 2)
        printf("%u\n", (unsigned)m68k_irq_punto((uint16_t)strtoul(argv[i], 0, 16), (uint32_t)strtoul(argv[i + 1], 0, 10)));
    return 0;
}
"""


class M68kIrq(unittest.TestCase):
    def test_la_cabecera_sale_de_los_datos(self):
        with open(os.path.join(AQUI, "m68k_irq_tabla.h"), encoding="utf-8", newline="") as f:
            self.assertEqual(f.read(), gen_irq_tabla.generar(gen_irq_tabla.leer()), "correr gen_irq_tabla.py")

    def test_la_tabla_cubre_las_entradas_de_mame(self):
        entradas = gen_irq_tabla.leer()
        self.assertEqual(len(entradas), 1525)
        self.assertEqual(entradas[0][:2], (0x0000, 0xFFF8), "la primera: ORI.B #,Dn")

    def test_puntos_conocidos(self):
        cc = shutil.which("clang") or shutil.which("gcc") or shutil.which("cc")
        if not cc:
            self.skipTest("sin compilador de C")
        with tempfile.TemporaryDirectory() as d:
            principal = os.path.join(d, "p.c")
            with open(principal, "w", encoding="utf-8") as f:
                f.write(PRINCIPAL)
            exe = os.path.join(d, "p.exe" if os.name == "nt" else "p")
            c = subprocess.run([cc, "-std=c99", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS", "-I", AQUI, "-o", exe,
                                principal, os.path.join(AQUI, "m68k_irq.c")], capture_output=True, text=True)
            self.assertEqual(c.returncode, 0, c.stderr)
            argumentos = [x for op, ciclos, _ in CASOS for x in ("%04x" % op, str(ciclos))]
            salida = subprocess.run([exe] + argumentos, capture_output=True, text=True, check=True).stdout.split()
        self.assertEqual([int(x) for x in salida], [punto for _, _, punto in CASOS])


if __name__ == "__main__":
    unittest.main()
