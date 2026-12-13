"""Compara el audio de MAME (-wavwrite) con el de `ssrun --wav`.

Uso: uv run --with numpy --with scipy python comparar_audio.py MAME.wav MIO.wav

Las dos grabaciones llevan el mismo tiempo de emulación, pero MAME remuestrea a 48000 Hz y ssrun guarda las muestras
del chip (55930 Hz), así que no se pueden restar muestra a muestra. Se remuestrea la de ssrun a 48000 Hz con
resample_poly de scipy (o interpolación lineal si no está) y se compara: nivel (RMS) por tramos de 0,1 s, correlación en cada tramo tras alinear con el
mejor desfase de hasta 20 ms, y el espectro medio de cada una.
"""
import sys
import wave

import numpy as np

try:
    from scipy.signal import resample_poly
except ImportError:      # sin scipy se interpola en línea recta (más ruido en los agudos)
    resample_poly = None


def leer(ruta):
    with wave.open(ruta, "rb") as w:
        n, canales, tasa = w.getnframes(), w.getnchannels(), w.getframerate()
        datos = np.frombuffer(w.readframes(n), dtype="<i2").reshape(-1, canales).astype(np.float64)
    return datos, tasa


def remuestrear(x, de, a):
    if resample_poly is not None:
        from math import gcd
        g = gcd(a, de)
        return resample_poly(x, a // g, de // g, axis=0)
    n = int(len(x) * a / de)
    t = np.arange(n) * de / a
    i = np.minimum(t.astype(np.int64), len(x) - 2)
    f = (t - i)[:, None]
    return x[i] * (1 - f) + x[i + 1] * f


mame, tm = leer(sys.argv[1])
mio, tt = leer(sys.argv[2])
mio = remuestrear(mio, tt, tm)
n = min(len(mame), len(mio))
print(f"MAME {len(mame)/tm:.2f} s a {tm} Hz; ssrun {len(mio)/tm:.2f} s (remuestreado desde {tt} Hz)")
mame, mio = mame[:n], mio[:n]

tramo = tm // 10
filas = n // tramo
rms = lambda a: np.sqrt(np.mean(a**2))
print(f"nivel global: MAME {rms(mame):.1f}, ssrun {rms(mio):.1f}")

corr_t, rel_t = [], []
for k in range(filas):
    a = mame[k * tramo:(k + 1) * tramo].mean(axis=1)
    b = mio[k * tramo:(k + 1) * tramo].mean(axis=1)
    ra, rb = rms(a), rms(b)
    if ra < 20 and rb < 20:
        continue
    rel_t.append(rb / ra if ra > 0 else np.inf)
    # mejor desfase de hasta 20 ms
    mejor = -1.0
    for d in range(-tm // 50, tm // 50 + 1, 4):
        if d >= 0:
            x, y = a[d:], b[:len(b) - d]
        else:
            x, y = a[:d], b[-d:]
        if rms(x) == 0 or rms(y) == 0:
            continue
        c = float(np.dot(x, y) / (np.linalg.norm(x) * np.linalg.norm(y)))
        mejor = max(mejor, c)
    corr_t.append(mejor)
corr_t = np.array(corr_t)
print(f"tramos con sonido: {len(corr_t)} de {filas}")
if len(corr_t):
    print(f"correlación por tramo: mediana {np.median(corr_t):.3f}, mínima {corr_t.min():.3f}, "
          f"tramos con más de 0,9: {(corr_t > 0.9).sum()}, menos de 0,5: {(corr_t < 0.5).sum()}")
    rel = np.array(rel_t)
    print(f"relación de niveles ssrun/MAME por tramo: mediana {np.median(rel):.3f}, mín {rel.min():.3f}, máx {rel.max():.3f}")

# espectro medio por bandas
def banda(a, bandas):
    x = a.mean(axis=1)
    m = len(x) // 4096
    esp = np.abs(np.fft.rfft(x[:m * 4096].reshape(m, 4096) * np.hanning(4096), axis=1)).mean(axis=0)
    f = np.fft.rfftfreq(4096, 1 / tm)
    return [esp[(f >= lo) & (f < hi)].mean() for lo, hi in bandas]

bandas = [(0, 200), (200, 800), (800, 3000), (3000, 8000), (8000, 20000)]
ea, eb = banda(mame, bandas), banda(mio, bandas)
for (lo, hi), a, b in zip(bandas, ea, eb):
    print(f"banda {lo:5d}-{hi:5d} Hz: MAME {a:9.1f}, ssrun {b:9.1f}, relación {b / a if a else float('nan'):.3f}")
