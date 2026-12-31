#!/usr/bin/env python3
"""Fa data/teatro/rilievo.bin dalle altezze SRTM della NASA (pubblico dominio).

  python3 -I tools/rilievo.py <cartella coi quattro .hgt.gz> <uscita.bin> [prova.png]

Servono N45E011, N45E012, N46E011, N46E012 (1 secondo d'arco). La griglia è ogni 100 m nelle coordinate della scena.
La pianura resta a zero: si toglie la sua pendenza, che va dal mare ai 130 metri di Bassano, e quello che le sporge meno di 10 metri.
Le quote del gioco sono quindi sopra la pianura vicina, non sul mare: il Grappa perde un centinaio di metri. [C]
Formato: una riga di testo «ALIRIL 1 x0 y0 passo nx ny scala\\n», poi nx*ny interi a 16 bit little-endian, da sud a nord; metri = valore / scala.
"""
import gzip, sys, math, tomllib
import numpy as np
from scipy import ndimage as nd

LAT0, LON0, GRADO, PASSO, SCALA = 45.8189, 12.2544, 111195.0, 100.0, 8
SUD, OVEST, NORD, EST = 45.20, 11.01, 46.50, 12.99
SPECCHIO = 300        # nodi: trenta chilometri

def main():
    dove, esce = sys.argv[1], sys.argv[2]
    q = {}
    for la in (45, 46):
        for lo in (11, 12):
            with gzip.open(f"{dove}/N{la}E0{lo}.hgt.gz") as f: b = f.read(3601 * 3601 * 2 + 1)
            assert len(b) == 3601 * 3601 * 2, "tessera della misura sbagliata"
            q[la, lo] = np.frombuffer(b, ">i2").reshape(3601, 3601).astype(np.float32)
    a = np.vstack([np.hstack([q[46, 11][:-1, :-1], q[46, 12][:-1]]), np.hstack([q[45, 11][:, :-1], q[45, 12]])])[::-1]   # riga 0 = 45 N
    a = np.maximum(a, 0)
    kx = GRADO * math.cos(math.radians(LAT0))
    x0, x1 = (OVEST - LON0) * kx, (EST - LON0) * kx; y0, y1 = (SUD - LAT0) * GRADO, (NORD - LAT0) * GRADO
    x0, y0 = math.ceil(x0 / PASSO) * PASSO, math.ceil(y0 / PASSO) * PASSO
    nx, ny = int((x1 - x0) / PASSO), int((y1 - y0) / PASSO)
    X, Y = np.meshgrid(x0 + np.arange(nx) * PASSO, y0 + np.arange(ny) * PASSO)
    col, rig = (X / kx + LON0 - 11) * 3600, (Y / GRADO + LAT0 - 45) * 3600
    h = nd.map_coordinates(nd.uniform_filter(a, (3, 4)), [rig, col], order=1)         # media su un centinaio di metri
    # la pianura: dove su tre chilometri il terreno sale poco, unita al mare
    m = nd.median_filter(h, 7); gy, gx = np.gradient(nd.gaussian_filter(m, 4), PASSO)
    piano = (np.hypot(gx, gy) < 0.012) & (h < 175)
    et, _ = nd.label(nd.binary_opening(piano, iterations=3)); piano = et == et[int((45.5 - SUD) * GRADO / PASSO), int((12.1 - OVEST) * kx / PASSO)]
    liscia = nd.gaussian_filter(np.where(piano, h, 0), 6) / np.maximum(nd.gaussian_filter(piano * 1.0, 6), 1e-6)
    vicino = nd.distance_transform_edt(~piano, return_distances=False, return_indices=True)       # sotto i colli si prolunga quella del piede più vicino
    base = nd.gaussian_filter(liscia[tuple(vicino)], 25); base = np.where(piano, liscia, base)
    base = nd.gaussian_filter(base, 4)
    base = np.minimum(base, 150)
    r = h - base
    t = np.clip((r - 10) / 25, 0, 1); z = np.where(r > 10, r * t * t * (3 - 2 * t), 0)
    et, n = nd.label(z > 0)                                                          # via i dossi isolati: argini, cavalcavia, case
    alto = nd.maximum(z, et, np.arange(n + 1)); grande = nd.sum(z > 0, et, np.arange(n + 1)); buoni = (alto > 30) & (grande > 25); buoni[0] = False
    z = np.where(buoni[et], z, 0)
    # a ovest i dati finiscono a 11,01 gradi, e il teatro a 11,06: per chi guarda da là i monti proseguono, specchiati. Non sono veri. [S]
    z = np.hstack([z[:, SPECCHIO:0:-1], z]); x0 -= SPECCHIO * PASSO; nx += SPECCHIO; h, base = (np.hstack([q_[:, SPECCHIO:0:-1], q_]) for q_ in (h, base))
    # i campi d'aviazione di montagna: un prato in piano, che si raccorda al resto in quattrocento metri. [S]
    with open(__file__.rsplit("/", 2)[0] + "/data/teatro/piave.toml", "rb") as f: campi = tomllib.load(f)["campi"]
    for c in campi:
        la, lo = c["punto"]; d = np.hypot(np.arange(nx) * PASSO + x0 - (lo - LON0) * kx, (np.arange(ny) * PASSO + y0 - (la - LAT0) * GRADO)[:, None])
        if d.min() > 100 or c.get("acqua"): continue                                 # le stazioni degli idrovolanti stanno sull'acqua; quelle oltre il bordo est sono di rilievo_est.py
        q = float(np.median(z[d < 400])); t = np.clip((d - 480) / 420, 0, 1); t = t * t * (3 - 2 * t)
        if q > 0 or z[d < 480].max() > 0: print(f"  campo di {c['nome']}: {q:.0f} m, dislivello tolto {np.ptp(z[d < 480]):.0f} m"); z = q + (z - q) * t
    with open(esce, "wb") as f:
        f.write(f"ALIRIL 1 {x0:.0f} {y0:.0f} {PASSO:.0f} {nx} {ny} {SCALA}\n".encode()); f.write(np.round(z * SCALA).astype("<i2").tobytes())
    print(f"{nx} x {ny}, massimo {z.max():.0f} m, pianura {100 * (z == 0).mean():.0f}%")
    def in_(la, lo): return tuple(int(round(v)) for v in (((la - LAT0) * GRADO - y0) / PASSO, ((lo - LON0) * kx - x0) / PASSO))
    for n_, la, lo in (("Istrana", 45.685, 12.10), ("Montello", 45.81, 12.13), ("Conegliano", 45.887, 12.297), ("Grappa", 45.8728, 11.7994), ("Asiago", 45.876, 11.51), ("Bassano", 45.766, 11.734), ("Feltre", 46.018, 11.907), ("Belluno", 46.14, 12.217), ("Thiene", 45.707, 11.477), ("Aviano", 46.03, 12.6), ("Nervesa", 45.823, 12.203), ("Pederobba", 45.876, 11.95), ("Valdobbiadene", 45.901, 11.995), ("Vittorio", 45.99, 12.297)):
        i = in_(la, lo); print(f"  {n_:14s} terra {h[i]:6.0f}  pianura {base[i]:5.0f}  gioco {z[i]:6.0f}")
    if len(sys.argv) > 3:
        from PIL import Image
        gy, gx = np.gradient(z, PASSO); luce = np.clip(0.75 - 0.9 * gx * -1 * 0.7 - 0.9 * gy, 0.15, 1.2) / 1.2
        c = np.dstack([np.where(z == 0, 150, 120 + z / 25), np.where(z == 0, 170, 150 + z / 40), np.where(z == 0, 120, 90 + z / 20)]) * luce[..., None]
        Image.fromarray(np.clip(c, 0, 255).astype("uint8")[::-1]).save(sys.argv[3])
main()
