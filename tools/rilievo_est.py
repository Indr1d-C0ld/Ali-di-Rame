#!/usr/bin/env python3
"""Aggiunge a data/teatro/rilievo.bin il golfo di Trieste, il Carso e l'Istria, dalle altezze SRTM della NASA (pubblico dominio).

  python3 -I tools/rilievo_est.py <cartella coi sei .hgt.gz> <ovest.bin> <uscita.bin> [prova.png]

ovest.bin è quello che fa tools/rilievo.py: i suoi nodi si ricopiano tali e quali, perché chi ha già una campagna ritrovi la terra di prima.
Servono N45E012, N45E013, N46E012, N46E013. La griglia nuova arriva a 13,99 gradi est e scende di 19,2 km a sud, fin sotto Orsera.
Qui la pianura è quella del Friuli, e si toglie come di là; sul Carso e in Istria non ce n'è, e le quote si contano dal mare. [C]
Dove la carta del gioco ha l'acqua la terra è a zero: la costa è disegnata a mano, e quella vera non ci combacia al metro.
Formato 2: come l'1, con in fondo le righe aggiunte sotto l'origine: «ALIRIL 2 x0 y0 passo nx ny scala giu\\n»; y0 è quello di prima.
"""
import gzip, sys, math, tomllib
import numpy as np
from scipy import ndimage as nd

LAT0, LON0, GRADO, PASSO, SCALA = 45.8189, 12.2544, 111195.0, 100.0, 8
GIU, EST, SPECCHIO, CUCE = 192, 13.99, 200, 60        # righe in più a sud (sei riquadri); fin dove c'è terra vera; nodi specchiati oltre; nodi per raccordarsi all'ovest

def main():
    dove, vecchio, esce = sys.argv[1:4]
    with open(vecchio, "rb") as f:
        t = f.readline().split(); assert t[:2] == [b"ALIRIL", b"1"], "serve il file di tools/rilievo.py"
        x0, y0, nx0, ny0 = float(t[2]), float(t[3]), int(t[5]), int(t[6]); ovest = np.frombuffer(f.read(), "<i2").reshape(ny0, nx0)
    q = {}
    for la in (45, 46):
        for lo in (12, 13):
            with gzip.open(f"{dove}/N{la}E0{lo}.hgt.gz") as f: b = f.read(3601 * 3601 * 2 + 1)
            assert len(b) == 3601 * 3601 * 2, "tessera della misura sbagliata"
            q[la, lo] = np.frombuffer(b, ">i2").reshape(3601, 3601).astype(np.float32)
    a = np.vstack([np.hstack([q[46, 12][:-1, :-1], q[46, 13][:-1]]), np.hstack([q[45, 12][:, :-1], q[45, 13]])])[::-1]   # riga 0 = 45 N
    a = np.maximum(a, 0)
    kx = GRADO * math.cos(math.radians(LAT0))
    nx, ny, ys = int(((EST - LON0) * kx - x0) / PASSO) + 1, ny0 + GIU, y0 - GIU * PASSO
    da = nx0 - 300                                                                   # si comincia trenta chilometri prima della cucitura, per i filtri
    x, y = x0 + np.arange(da, nx) * PASSO, ys + np.arange(ny) * PASSO
    X, Y = np.meshgrid(x, y); lon, lat = X / kx + LON0, Y / GRADO + LAT0
    h = nd.map_coordinates(nd.uniform_filter(a, (3, 4)), [(lat - 45) * 3600, (lon - 12) * 3600], order=1)
    with open(__file__.rsplit("/", 2)[0] + "/data/teatro/piave.toml", "rb") as f: carta = tomllib.load(f)
    mare = np.zeros(h.shape, bool)
    for z_ in carta["acqua"]:
        if z_.get("lago"): continue
        p = np.array(z_["punti"]); px, py = (p[:, 1] - LON0) * kx, (p[:, 0] - LAT0) * GRADO; dentro = np.zeros(h.shape, bool)
        for i in range(len(p)):
            j = i - 1; taglia = (py[i] > Y) != (py[j] > Y)
            if py[i] != py[j]: dentro ^= taglia & (X < (px[j] - px[i]) * (Y - py[i]) / (py[j] - py[i]) + px[i])
        mare |= dentro
    # la pianura del Friuli, come in rilievo.py; a sud-est della foce del Timavo vale solo il mare
    m = nd.median_filter(h, 7); gy, gx = np.gradient(nd.gaussian_filter(m, 4), PASSO)
    friuli = (lat > 45.60) & (lon < 13.62 - np.clip(45.80 - lat, 0, 1) * 0.5)
    piano = (np.hypot(gx, gy) < 0.012) & (h < 175) & friuli
    et, _ = nd.label(nd.binary_opening(piano, iterations=3)); seme = (int((45.80 - LAT0) * GRADO / PASSO - ys / PASSO), int(((13.10 - LON0) * kx - x[0]) / PASSO))
    assert et[seme] > 0, "la pianura di Latisana non si trova"
    piano = (et == et[seme]) | mare
    liscia = nd.gaussian_filter(np.where(piano, h, 0), 6) / np.maximum(nd.gaussian_filter(piano * 1.0, 6), 1e-6)
    vicino = nd.distance_transform_edt(~piano, return_distances=False, return_indices=True)
    base = nd.gaussian_filter(liscia[tuple(vicino)], 25); base = np.minimum(nd.gaussian_filter(np.where(piano, liscia, base), 4), 150)
    r = h - base; t = np.clip((r - 10) / 25, 0, 1); z = np.where(r > 10, r * t * t * (3 - 2 * t), 0)
    d = nd.distance_transform_edt(~mare); t = np.clip((d - 3) / 3, 0, 1); z = np.where(mare, 0, z * t * t * (3 - 2 * t))      # il gioco arrotonda la costa: si lascia una striscia, poi si sale in trecento metri
    et, n = nd.label(z > 0)
    alto = nd.maximum(z, et, np.arange(n + 1)); grande = nd.sum(z > 0, et, np.arange(n + 1)); buoni = (alto > 30) & (grande > 25); buoni[0] = False
    z = np.where(buoni[et], z, 0)
    # la cucitura: l'ovest resta com'è, e la terra nuova parte dalla sua quota
    c = nx0 - 1 - da; bordo = ovest[:, -1] / SCALA; t = np.clip(np.arange(z.shape[1] - c) / CUCE, 0, 1); t = 1 - t * t * (3 - 2 * t)
    print(f"cucitura: scarto medio {np.abs(bordo - z[GIU:, c]).mean():.1f} m, massimo {np.abs(bordo - z[GIU:, c]).max():.0f} m")
    z[GIU:, c:] = np.maximum(0, z[GIU:, c:] + (bordo - z[GIU:, c])[:, None] * t); z[GIU:, c:][mare[GIU:, c:]] = 0
    tutto = np.zeros((ny, nx), "<i2"); tutto[:, nx0:] = np.round(z[:, c + 1:] * SCALA); tutto[GIU:, :nx0] = ovest
    if (z[:GIU, :c + 1] > 0).any(): print("attenzione: a sud-ovest ci sarebbero dei colli, lasciati a zero")
    tutto = np.hstack([tutto, tutto[:, -2:-2 - SPECCHIO:-1]])                          # oltre 13,99 gradi i monti proseguono specchiati, come a ovest. Non sono veri. [S]
    with open(esce, "wb") as f: f.write(f"ALIRIL 2 {x0:.0f} {y0:.0f} {PASSO:.0f} {tutto.shape[1]} {ny} {SCALA} {GIU}\n".encode()); f.write(tutto.astype("<i2").tobytes())
    print(f"{tutto.shape[1]} x {ny}, massimo a est {z[:, c:].max():.0f} m")
    def in_(la, lo): return int(round(((la - LAT0) * GRADO - ys) / PASSO)), int(round(((lo - LON0) * kx - x0) / PASSO))
    for n_, la, lo in (("Trieste, S. Giusto", 45.6465, 13.7725), ("Opicina", 45.688, 13.788), ("M. Cocusso", 45.6402, 13.8963), ("Duino", 45.773, 13.606), ("M. Hermada", 45.795, 13.650), ("S. Michele", 45.884, 13.559), ("Gorizia", 45.945, 13.620), ("Sabotino", 45.988, 13.636),
                       ("Udine", 46.064, 13.235), ("Palmanova", 45.905, 13.310), ("M. Matajur", 46.212, 13.530), ("Buie", 45.408, 13.660), ("Montona", 45.337, 13.828), ("Visignano", 45.277, 13.739), ("Parenzo", 45.227, 13.600)):
        i = in_(la, lo); k = (i[0], i[1] - da); print(f"  {n_:18s} terra {h[k]:6.0f}  base {base[k]:5.0f}  gioco {tutto[i] / SCALA:6.0f}")
    if len(sys.argv) > 4:
        from PIL import Image
        v = tutto / SCALA; gy, gx = np.gradient(v, PASSO); luce = np.clip(0.75 + 0.63 * gx * 3 - 0.9 * gy * 3, 0.15, 1.2) / 1.2
        c_ = np.dstack([np.where(v == 0, 150, 120 + v / 25), np.where(v == 0, 170, 150 + v / 40), np.where(v == 0, 120, 90 + v / 20)]) * luce[..., None]
        c_[:, da:nx][mare] = (60, 100, 130); Image.fromarray(np.clip(c_, 0, 255).astype("uint8")[::-1]).save(sys.argv[4])
main()
