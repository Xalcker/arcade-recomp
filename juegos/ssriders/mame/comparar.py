"""Compara las capturas de MAME con las de ssridersrun: píxeles distintos y diferencia máxima por canal.

Uso: comparar.py CARPETA_MAME CARPETA_SSRUN CARPETA_SALIDA [CADA [PRIMERO [N]]]
  La captura j de MAME (0000.png, 0001.png...) se compara con cuadro_<PRIMERO + j * CADA>.png de ssridersrun.
  Por omisión CADA = 250, PRIMERO = CADA y N = 12 (captura.lua); para variantes.lua: 10 1510 36.
En CARPETA_SALIDA deja una imagen por captura con MAME | ssridersrun | diferencia (x4).
"""
import sys
from pathlib import Path
from PIL import Image, ImageChops

mame = Path(sys.argv[1])
mias = Path(sys.argv[2])
salida = Path(sys.argv[3])
cada = int(sys.argv[4]) if len(sys.argv) > 4 else 250
primero = int(sys.argv[5]) if len(sys.argv) > 5 else cada
n = int(sys.argv[6]) if len(sys.argv) > 6 else 12
salida.mkdir(exist_ok=True)

for i in range(n):
    a = Image.open(mame / f"{i:04d}.png").convert("RGB")
    nombre = f"cuadro_{primero + i * cada:05d}.png"
    b = Image.open(mias / nombre).convert("RGB")
    d = ImageChops.difference(a, b)
    px = list(d.get_flattened_data()) if hasattr(d, "get_flattened_data") else list(d.getdata())
    distintos = sum(1 for p in px if p != (0, 0, 0))
    maximo = max(max(p) for p in px)
    caja = d.getbbox()
    print(f"{nombre}: {distintos} píxeles distintos de {len(px)} ({100*distintos/len(px):.2f}%), dif. máx {maximo}, caja {caja}")
    w, h = a.size
    lado = Image.new("RGB", (w * 3, h))
    lado.paste(a, (0, 0))
    lado.paste(b, (w, 0))
    lado.paste(d.point(lambda v: min(255, v * 4)), (w * 2, 0))
    lado.save(salida / nombre)
