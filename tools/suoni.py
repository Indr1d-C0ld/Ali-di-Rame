#!/usr/bin/env python3
"""Prepara data/suoni/ dalla «Free Firearm Sound Library» (Still North Media, CC0 1.0).

    python3 tools/suoni.py "tools/deps/spari/originale/Prepared SFX Library" data/suoni

vicino_*  il colpo da pochi metri, asciutto: Mosin-Nagant, Arisaka, Marlin, SKS, Tikka, M1917
largo_*   lo stesso colpo di lato, con l'aria e gli alberi attorno
boato_*   fucili a canna liscia, molto rallentati: la grana di un cannone e di uno scoppio. Non sono cannoni veri
tela_*, legno_*, metallo_*  una palla che entra: calcolati, con decine di modi e di schegge. Nessuno li ha registrati
"""
import sys
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

SR = 48000
VICINI = [("Mosin Nagant/M_21P", 4), ("Arisaka/E_25P", 2), ("Marlin 336/I_22P", 2), ("SKS/U_14P", 4), ("Tikka/W_29P", 1), ("1917/B_24P", 2)]
LARGHI = [("Mosin Nagant/M_26P", 3), ("Arisaka/E_18P", 2), ("Tikka/W_24P", 2), ("1917/B_16P", 2), ("SKS/U_19P", 2)]
BOATI = [("Mossberg/N_26P", 2), ("Nova/O_17P", 2), ("Model 12/K_17P", 2)]

ARMA = {"Mosin Nagant": "mosin", "Arisaka": "arisaka", "Marlin 336": "marlin", "SKS": "sks", "Tikka": "tikka", "1917": "m1917", "Mossberg": "mossberg", "Nova": "nova", "Model 12": "model12"}

ECO = 0.22


def leggi(radice, nome):
    sr, x = wavfile.read(radice / (nome + ".wav"))
    x = x.astype(np.float64) / np.abs(x).max()
    x = signal.resample_poly(x, SR, sr, axis=0)
    return signal.sosfiltfilt(signal.butter(2, 35, "high", fs=SR, output="sos"), x, axis=0)


def colpi(x, quanti):
    """Dove comincia ogni botta: si guarda nei bassi, che lo schiocco della palla non ha."""
    m = x.mean(1)
    bassi = np.abs(signal.sosfiltfilt(signal.butter(3, [70, 420], "band", fs=SR, output="sos"), m))
    bassi = signal.sosfiltfilt(signal.butter(2, 120, "low", fs=SR, output="sos"), bassi)
    cime, _ = signal.find_peaks(bassi, height=0.35 * bassi.max(), distance=int(1.5 * SR))
    fuori = []
    for c in cime[:quanti]:
        a = max(0, c - int(0.030 * SR))
        soglia = 0.45 * np.abs(m[a:c + int(0.010 * SR)]).max()
        prime = np.nonzero(np.abs(m[a:c + int(0.010 * SR)]) > soglia)[0]
        # l'ultimo gruppo di picchi prima della cima dei bassi è la bocca; quello di prima, se c'è, è la palla
        inizio = prime[0]
        for p, q in zip(prime, prime[1:]):
            if q - p > int(0.006 * SR):
                inizio = q
        fuori.append(a + inizio)
    return fuori


def taglia(x, da, dura, sfuma):
    prima = int(0.0004 * SR)
    a = max(0, da - prima)
    y = x[a:a + int(dura * SR)].copy()
    y[:prima] *= np.linspace(0, 1, prima) ** 2
    n = min(len(y), int(sfuma * SR))
    y[-n:] *= 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, n))
    return y


def scrivi(dove, nome, y):
    y = y / np.abs(y).max()
    n = np.random.default_rng(len(y)).triangular(-1, 0, 1, len(y))
    wavfile.write(dove / f"{nome}.wav", SR, np.clip(np.round(y * 32000 + n * 0.5), -32767, 32767).astype(np.int16))


def registrati(radice, dove, lista, nome, dura, sfuma, lento=1.0):
    tutti = 0
    for f, quanti in lista:
        x, k = leggi(radice, f), 0
        for da in colpi(x, quanti):
            for lato in (0, 1):                     # due microfoni diversi: due riprese diverse
                y = taglia(x[:, lato], da, dura / lento, sfuma / lento)
                if np.abs(y).max() < 0.05:
                    continue
                if nome != "vicino":               # le riprese sono compresse: l'eco vi suona forte come il colpo, e all'aperto non è così
                    k0 = int(0.055 * SR)
                    troppo = np.abs(y[k0:]).max() / (ECO * np.abs(y[:k0]).max())
                    if troppo > 1:
                        y[k0:] /= 1 + (troppo - 1) * np.minimum(1, np.arange(len(y) - k0) / (0.02 * SR))
                if lento > 1:
                    y = signal.resample_poly(y, int(round(lento * 100)), 100)
                    y = signal.sosfilt(signal.butter(2, 26, "high", fs=SR, output="sos"), y)
                scrivi(dove, f"{nome}_{ARMA[f.split('/')[0]]}_{k:02d}", y)
                k += 1
        tutti += k
    return tutti


def impatto(c, materia):
    """Una palla che entra, a una nota di riferimento; il gioco la sposta secondo il pezzo colpito."""
    n = int(SR * dict(tela=0.16, legno=0.30, metallo=0.42)[materia])
    t = np.arange(n) / SR
    y = np.zeros(n)
    rumore = lambda a, b, dura, da=0.0: np.where(t >= da, np.exp(-(t - da).clip(0) / dura), 0) * signal.sosfilt(signal.butter(2, [a, b], "band", fs=SR, output="sos"), c.normal(size=n)) * np.sqrt(8000 / (b - a))
    def modi(f0, rapporti, dura, forza, da=0.0, piega=0.0):
        for r in rapporti:
            f, d = f0 * r * c.uniform(0.985, 1.015), dura / r ** 0.75 * c.uniform(0.7, 1.3)
            if f < 16000:
                u = (t - da).clip(0)
                y[:] += np.where(t >= da, forza * c.uniform(0.4, 1.0) / r ** 0.35 * np.exp(-u / d) * np.sin(2 * np.pi * f * (u + piega * d * (1 - np.exp(-u / d))) + c.uniform(0, 6.3)), 0)
    if materia == "tela":            # il tamburo teso cede in un punto: schiaffo, nota che cala, il lembo che sbatte
        y += 1.1 * rumore(900, 7000, c.uniform(0.0025, 0.0045))
        modi(190, [1, 1.59, 2.14, 2.30, 2.65, 2.92, 3.16, 3.5, 4.06, 4.6, 5.13], 0.030, 0.40, piega=0.25)
        for k in range(c.integers(3, 7)):
            y += c.uniform(0.10, 0.28) * 0.75 ** k * rumore(1200, 5200, 0.0022, 0.012 + 0.016 * k + c.uniform(0, 0.006))
    elif materia == "legno":         # la fibra si apre: uno schianto, poi tanti piccoli
        y += 0.9 * rumore(1200, 9000, 0.0028)
        modi(260, [1, 2.76, 5.40, 8.93, 13.3, 1.45, 3.7, 6.6], 0.026, 0.55)
        for _ in range(c.integers(9, 20)):
            da = 0.004 + c.exponential(0.030)
            y += c.uniform(0.08, 0.42) * np.exp(-da / 0.07) * rumore(c.uniform(700, 2500), c.uniform(4500, 12000), c.uniform(0.0006, 0.0022), da)
            modi(c.uniform(700, 2600), [1, 2.7], 0.005, 0.16 * np.exp(-da / 0.06), da)
    else:                            # la lamiera e la ghisa: tante note che battono fra loro, e un attimo di stridio
        y += 0.8 * rumore(2500, 14000, 0.0016)
        modi(700, [1, 1.013, 1.52, 2.09, 2.83, 2.87, 3.6, 4.3, 5.42, 5.47, 6.8, 7.9, 9.4, 11.2, 13.6, 16.1], 0.075, 0.30)
        y += 0.22 * rumore(3500, 9500, c.uniform(0.012, 0.03), 0.001)
    y[-int(0.03 * SR):] *= np.linspace(1, 0, int(0.03 * SR))
    return y


def main():
    radice, dove = Path(sys.argv[1]), Path(sys.argv[2])
    dove.mkdir(parents=True, exist_ok=True)
    print("vicino", registrati(radice, dove, VICINI, "vicino", 0.42, 0.25))
    print("largo", registrati(radice, dove, LARGHI, "largo", 1.15, 0.75))
    print("boato", registrati(radice, dove, BOATI, "boato", 1.9, 1.2, 3.4))
    c = np.random.default_rng(1917)
    for m in ("tela", "legno", "metallo"):
        for k in range(10):
            scrivi(dove, f"{m}_{k:02d}", impatto(c, m))


main()
