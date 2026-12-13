"""Compara las capturas de MAME con las de ssrun: píxeles distintos y diferencia máxima por canal."""
import sys
from pathlib import Path
from PIL import Image, ImageChops

mame = Path(sys.argv[1])
mias = Path(sys.argv[2])
salida = Path(sys.argv[3])
salida.mkdir(exist_ok=True)

for i in range(12):
    a = Image.open(mame / f"{i:04d}.png").convert("RGB")
    nombre = f"cuadro_{(i + 1) * 250:05d}.png"
    b = Image.open(mias / nombre).convert("RGB")
    d = ImageChops.difference(a, b)
    px = list(d.get_flattened_data()) if hasattr(d, "get_flattened_data") else list(d.getdata())
    distintos = sum(1 for p in px if p != (0, 0, 0))
    maximo = max(max(p) for p in px)
    caja = d.getbbox()
    print(f"{nombre}: {distintos} píxeles distintos de {len(px)} ({100*distintos/len(px):.2f}%), dif. máx {maximo}, caja {caja}")
    # imagen lado a lado: MAME | mía | diferencia amplificada
    w, h = a.size
    lado = Image.new("RGB", (w * 3, h))
    lado.paste(a, (0, 0))
    lado.paste(b, (w, 0))
    lado.paste(d.point(lambda v: min(255, v * 4)), (w * 2, 0))
    lado.save(salida / nombre)
