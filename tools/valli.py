#!/usr/bin/env python3
"""Traccia fiumi, strade e ferrovie di montagna sul fondovalle vero.

  python3 tools/valli.py data/teatro/rilievo.bin data/teatro/piave.toml

Si danno i luoghi da cui la linea passa davvero; fra l'uno e l'altro la via più comoda la trova il cammino di costo minimo sul rilievo.
Riscrive nel teatro soltanto quello che sta fra «# --- valli: inizio» e «# --- valli: fine». I luoghi sono messi a mano [S], il resto è calcolato [C].
"""
import math, re, sys
import numpy as np
from scipy import ndimage as nd
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import dijkstra

LAT0, LON0, G = 45.8189, 12.2544, 111195.0
KX = G * math.cos(math.radians(LAT0))
f = open(sys.argv[1], "rb"); h = f.readline().split(); x0, y0, P = map(float, h[2:5]); nx, ny, sc = map(int, h[5:8])
Z = np.frombuffer(f.read(), "<i2").reshape(ny, nx) / sc
def nodo(p): return round(((p[0] - LAT0) * G - y0) / P), round(((p[1] - LON0) * KX - x0) / P)
def geo(j, i): return (y0 + j * P) / G + LAT0, (x0 + i * P) / KX + LON0
bagnato = np.zeros_like(Z, bool); ferrato = np.zeros_like(Z, bool); strada = np.zeros_like(Z, bool)

import tomllib
GJ, GI = np.mgrid[0:ny, 0:nx]; campi_ = np.zeros(Z.shape)
for c in tomllib.load(open(sys.argv[2], "rb"))["campi"]:
    j, i = nodo(c["punto"]); campi_[np.hypot(GJ - j, GI - i) * P < 420] = 1
for l in tomllib.load(open(sys.argv[2], "rb"))["acqua"]:               # e attraverso un lago nemmeno
    if not l.get("lago"): continue
    q = [nodo(v) for v in l["punti"]]; d = np.zeros(Z.shape, bool)
    for (ja, ia), (jb, ib) in zip(q, q[1:] + q[:1]):
        if ja != jb: d ^= ((ja > GJ) != (jb > GJ)) & (GI < (ib - ia) * (GJ - ja) / (jb - ja) + ia)
    campi_[nd.binary_dilation(d)] = 1

def via(a, b, che):
    (ja, ia), (jb, ib) = nodo(a), nodo(b)
    m = 90 if che != "strada" else 60
    j0, j1, i0, i1 = max(0, min(ja, jb) - m), min(ny, max(ja, jb) + m), max(0, min(ia, ib) - m), min(nx, max(ia, ib) + m)
    z = Z[j0:j1, i0:i1]; H, L = z.shape; n = np.arange(H * L).reshape(H, L)
    if che == "fiume": peso = 1 + (z - nd.minimum_filter(z, 25)) / 3.0
    else:
        acqua = nd.distance_transform_edt(~bagnato[j0:j1, i0:i1]) * P if bagnato[j0:j1, i0:i1].any() else np.full(z.shape, 1e9)
        peso = 1 + 0.3 * (acqua < 250) + 0.9 * (acqua < 130) + 3 * (acqua < 1)
        peso = peso + 12 * campi_[j0:j1, i0:i1]                       # attorno a un campo d'aviazione non ci passano strade né binari
        for altra in (ferrato, strada):
            w = altra[j0:j1, i0:i1]
            if w.any(): peso = peso + 0.5 * (nd.distance_transform_edt(~w) * P < 130)
    comodo = {"fiume": 9.0, "ferrovia": 0.030, "cremagliera": 0.11, "strada": 0.065}[che]
    R, C, V = [], [], []
    for dj, di in ((0, 1), (1, 0), (1, 1), (1, -1), (1, 2), (2, 1), (1, -2), (2, -1)):
        s = (slice(0, H - dj), slice(max(0, -di), L - max(0, di))); t = (slice(dj, H), slice(max(0, di), L + min(0, di)))
        l = math.hypot(dj, di) * P; q = np.abs(z[t] - z[s]) / l
        c = l * (peso[s] + peso[t]) / 2 * (1 + (q / comodo) ** 2)
        R.append(n[s].ravel()); C.append(n[t].ravel()); V.append(c.ravel())
    g = coo_matrix((np.concatenate(V), (np.concatenate(R), np.concatenate(C))), shape=(H * L, H * L)).tocsr()
    da, a_ = n[ja - j0, ia - i0], n[jb - j0, ib - i0]
    _, prima = dijkstra(g, directed=False, indices=da, return_predecessors=True)
    k, r = a_, []
    while k >= 0 and k != da: r.append((k // L + j0, k % L + i0)); k = prima[k]
    r.append((ja, ia)); r.reverse()
    q = np.array(r, float)
    for _ in range(2):                                                      # via i gradini della griglia
        w = q.copy(); w[1:-1] = (q[:-2] + 2 * q[1:-1] + q[2:]) / 4; q = w
    return q

def sfronda(q, toll):                                                       # Douglas-Peucker, in nodi
    if len(q) < 3: return [0, len(q) - 1] if len(q) > 1 else [0]
    a, b = q[0], q[-1]; d = b - a; l = max(1e-9, math.hypot(*d)); e = np.abs((q[:, 0] - a[0]) * d[1] - (q[:, 1] - a[1]) * d[0]) / l
    k = int(e.argmax())
    if e[k] < toll: return [0, len(q) - 1]
    return sfronda(q[:k + 1], toll)[:-1] + [k + v for v in sfronda(q[k:], toll)]

def linea(tappe, che, toll, piatti=()):
    """tappe: luoghi. Dopo quelli in piatti si va dritti: sono punti già buoni, in pianura."""
    pezzi = []
    for k in range(len(tappe) - 1):
        if k in piatti: q = np.array([nodo(tappe[k]), nodo(tappe[k + 1])], float)
        else: q = via(tappe[k], tappe[k + 1], che)
        pezzi.append(q[(1 if pezzi else 0):])
    q = np.vstack(pezzi); dove = {"fiume": bagnato, "ferrovia": ferrato, "cremagliera": ferrato, "strada": strada}[che]
    for a, b in zip(q[:-1], q[1:]):
        for t in np.linspace(0, 1, 2 + int(np.abs(b - a).max())):
            j, i = np.round(a + (b - a) * t).astype(int); dove[j, i] = True
    q = q[sfronda(q, toll)]
    return [geo(j, i) for j, i in q]

FIUMI = [      # nome, tappe, tratti dritti, larghezza a monte e a valle, intreccio, coda già tracciata in pianura
  ("PIAVE", [(46.140, 12.235), (46.090, 12.090), (46.040, 11.985), (45.945, 11.930), (45.880, 11.972)], (), 150, 300, 0.9, "PIAVE"),
  ("BRENTA", [(46.010, 11.290), (46.050, 11.460), (46.010, 11.640), (45.957, 11.710), (45.768, 11.733)], (), 14, 60, 0.4, "BRENTA"),
  ("Cismon", [(46.090, 11.830), (46.020, 11.790), (45.925, 11.728)], (), 25, 30, 0.6, None),
  ("ADIGE", [(46.145, 11.080), (46.068, 11.112), (45.985, 11.105), (45.905, 11.050), (45.870, 11.012)], (), 50, 55, 0.1, None),
  ("ASTICO", [(45.915, 11.290), (45.810, 11.365), (45.755, 11.440), (45.700, 11.545), (45.640, 11.610), (45.560, 11.630)], (2, 3, 4), 14, 30, 0.7, None),
  ("BACCHIGLIONE", [(45.650, 11.470), (45.600, 11.525), (45.548, 11.553), (45.470, 11.620), (45.440, 11.740), (45.400, 11.850), (45.360, 11.980), (45.335, 12.100)], (0, 1, 2, 3, 4, 5, 6), 10, 20, 0, None),
]
FERROVIE = [
  ("ferrovia", [(45.872, 11.953), (46.012, 11.905)], ()),                                             # Pederobba - Feltre
  ("ferrovia", [(46.012, 11.905), (46.040, 11.990), (46.137, 12.215)], ()),                           # Feltre - Belluno
  ("ferrovia", [(45.643, 11.784), (45.767, 11.742), (45.957, 11.703), (46.048, 11.455), (46.010, 11.300), (46.065, 11.235), (46.070, 11.118)], (0,)),      # la Valsugana
  ("ferrovia", [(46.145, 11.095), (46.070, 11.118), (45.892, 11.035)], ()),                           # l'Adige
  ("ferrovia", [(45.643, 11.784), (45.560, 11.560), (45.541, 11.541), (45.505, 11.400), (45.430, 11.170), (45.425, 11.060)], (0, 1, 2, 3, 4)),
  ("ferrovia", [(45.541, 11.541), (45.500, 11.670), (45.417, 11.880), (45.450, 12.010), (45.482, 12.232)], (0, 1, 2, 3)),
  ("ferrovia", [(45.541, 11.541), (45.620, 11.510), (45.705, 11.480), (45.713, 11.365)], (0, 1)),       # Vicenza - Thiene - Schio
  ("cremagliera", [(45.705, 11.480), (45.755, 11.425), (45.870, 11.505)], ()),                        # Thiene - Rocchette - Asiago
]
STRADE = [
  ([(45.876, 11.950), (45.935, 11.920), (46.018, 11.906)], ()),
  ([(45.901, 11.995), (45.925, 11.950)], ()),
  ([(46.018, 11.906), (46.040, 11.990), (46.137, 12.215)], ()),
  ([(45.990, 12.297), (46.145, 12.310)], ()),
  ([(45.767, 11.736), (45.957, 11.705), (46.050, 11.455), (46.012, 11.305), (46.062, 11.238), (46.068, 11.122)], ()),
  ([(45.957, 11.705), (46.020, 11.800), (46.018, 11.906)], ()),
  ([(46.145, 11.100), (46.068, 11.122), (45.890, 11.040)], ()),
  ([(45.767, 11.736), (45.745, 11.655), (45.707, 11.570), (45.708, 11.477), (45.713, 11.357)], (0, 1)),
  ([(45.547, 11.546), (45.640, 11.545), (45.708, 11.477), (45.755, 11.430), (45.803, 11.353), (45.900, 11.300)], (0, 1)),
  ([(45.755, 11.430), (45.850, 11.435), (45.876, 11.510), (45.890, 11.548), (45.947, 11.655), (45.957, 11.705)], ()),      # il Costo, Asiago, Gallio, Enego
  ([(45.745, 11.655), (45.820, 11.600), (45.876, 11.510)], ()),                                        # Marostica - Conco - Asiago
  ([(45.547, 11.546), (45.640, 11.550), (45.649, 11.784)], (1,)),
  ([(45.547, 11.546), (45.505, 11.410), (45.430, 11.170), (45.425, 11.060)], (0, 1, 2)),
  ([(45.547, 11.546), (45.500, 11.690), (45.410, 11.875), (45.440, 12.050), (45.491, 12.243)], (0, 1, 2, 3)),
  ([(45.713, 11.357), (45.785, 11.225), (45.890, 11.040)], ()),                                        # il Pian delle Fugazze
  ([(45.767, 11.736), (45.835, 11.760), (45.873, 11.800)], ()),                                        # la strada Cadorna
]
def punti(v, w=None): return "[" + ", ".join(f"[{la:.4f}, {lo:.4f}" + (f", {w(k / max(1, len(v) - 1)):.0f}, {w.__defaults__[0]:g}" if w else "") + "]" for k, (la, lo) in enumerate(v)) + "]"

t = open(sys.argv[2]).read(); fuori = []
capo = lambda n: re.search(r'\[\[fiume\]\]\nnome = "' + n + r'"\n(?:da = [^\n]*\n)?(?:nemico = true[^\n]*\n)?punti = \[', t)
for nome, tappe, dritti, w0, w1, intr, coda in FIUMI:
    v = linea(tappe, "fiume", 0.8, dritti); w = lambda u, i=intr, a=w0, b=w1: a + (b - a) * u
    s = punti(v, w)
    if coda:            # si attacca alla parte di pianura, che resta com'è: via i punti vecchi fino a quello dove finisce la valle
        m = capo(coda); fine = re.search(r"\[" + re.escape(f"{tappe[-1][0]:.3f}, {tappe[-1][1]:.3f}"), t[m.end():]).start() + m.end()
        t = t[:m.end()] + s[1:-1].rsplit(", [", 1)[0] + ", " + t[fine:]
    else: fuori.append(f'[[fiume]]\nnome = "{nome}"\npunti = {s}')
for che, tappe, dritti in FERROVIE: fuori.append(f"[[ferrovia]]\npunti = {punti(linea(tappe, che, 0.6, dritti))}")
for tappe, dritti in STRADE: fuori.append(f"[[strada]]\npunti = {punti(linea(tappe, 'strada', 0.6, dritti))}")
a, b = "# --- valli: inizio (le scrive tools/valli.py)\n", "# --- valli: fine\n"
if a in t: t = t[:t.index(a)] + t[t.index(b) + len(b):]
open(sys.argv[2], "w").write(t.rstrip("\n") + "\n\n" + a + "\n".join(fuori) + "\n" + b)
print(len(fuori), "linee")
