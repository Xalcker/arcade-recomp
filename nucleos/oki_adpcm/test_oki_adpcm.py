"""El aviso de licencia del ADPCM de OKI (nucleos/oki_adpcm). La cuenta la prueban los dos chips que la usan (okim6295 y msm5205).

    python -m unittest discover -s nucleos/oki_adpcm -p "test_*.py"
"""
import os
import re
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))


class Licencia(unittest.TestCase):
    def test_aviso_completo(self):
        with open(os.path.join(AQUI, "oki_adpcm.h"), encoding="utf-8") as f:
            texto = re.sub(r"\s*\n\s*\*\s*", " ", f.read())
        for fragmento in ("BSD-3-Clause", "Andrew Gardner, Aaron Giles", "Redistribution and use in source and binary forms",
                          "retain the above copyright notice", "Neither the name of the copyright holder", 'PROVIDED BY THE COPYRIGHT HOLDERS AND '
                          'CONTRIBUTORS "AS IS"', "POSSIBILITY OF SUCH DAMAGE"):
            self.assertIn(fragmento, texto)


if __name__ == "__main__":
    unittest.main()
