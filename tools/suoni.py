#!/usr/bin/env python3
"""Prepara data/suoni/ da due raccolte CC0: la «Free Firearm Sound Library» (Still North Media) e BigSoundBank (Joseph Sardin).

    python3 tools/suoni.py "tools/deps/spari/originale/Prepared SFX Library" tools/deps/colpi data/suoni

vicino_*  il colpo da pochi metri, asciutto: Mosin-Nagant, Arisaka, Marlin, SKS, Tikka, M1917
largo_*   lo stesso colpo di lato, con l'aria e gli alberi attorno
boato_*   fucili a canna liscia, molto rallentati: la grana di un cannone e di uno scoppio. Non sono cannoni veri
tela_*, legno_*, metallo_*, terra_*, goccia_*             una palla che entra
strappo_*, schianto_*, lamiera_*, tonfo_*, rametto_*, acqua_*   pezzi che cedono, atterraggi di fortuna, scoppi nell'acqua

Nessuno ha registrato palle in un biplano, né biplani che cadono: sono stoffa strappata, asce, rami, latta, lamiere, una sedia, un tuffo.
Le riprese di BigSoundBank si scaricano a mano (il sito non vuole che lo faccia un programma): i numeri sono in LICENZA.txt.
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


# --- i colpi a segno, le rotture e gli schianti: BigSoundBank, CC0. (numero, secondo) di ogni attacco
STRAPPI = [(13, t) for t in (0.13, 0.52, 0.85, 1.88, 2.26, 2.58, 6.84)]
RAMETTI = [(1300, 0.18), (1299, 3.74), (1299, 1.13), (1299, 0.25), (1299, 1.98), (1299, 3.96), (1299, 2.78), (1300, 0.90), (1300, 0.47), (1299, 1.63)]
CEPPO = [(705, t) for t in (5.73, 7.46, 9.24, 10.97, 12.68, 14.47, 16.19, 17.93, 19.71, 21.53, 23.37)]
ASCIA = [(536, t) for t in (0.16, 2.42, 4.71, 7.01, 9.07, 11.22, 13.43, 15.59, 17.62)]
CHIODO = [(5, t) for t in (2.83, 3.39, 3.99, 4.62, 5.24, 5.88, 6.50, 7.16, 8.45, 9.08, 9.71)]
PALA = [(1084, t) for t in (0.19, 3.24, 6.94, 10.40, 13.76, 17.18, 23.64)]
LATTA = [(246, 0.01), (246, 0.45), (246, 0.67), (246, 0.84)]
LAMIERE = [(1776, 0.07), (1771, 0.06), (1774, 0.12), (235, 0.01), (1776, 0.30), (1774, 0.38)]
SEDIA = [(516, t) for t in (0.48, 4.12, 4.31, 8.56, 8.76, 12.66, 17.27, 21.69, 26.30)]
ALBERO = [(2750, t) for t in (18.70, 18.85, 19.02, 19.38)]


class Colpi:
    """Le riprese scaricate in tools/deps/colpi: un pezzo alla volta, dal suo attacco."""

    def __init__(self, dove):
        self.dove, self.lette = Path(dove), {}

    def intera(self, n):
        if n not in self.lette:
            f, = self.dove.glob(f"*(ID {n:04d})*.wav")
            sr, x = wavfile.read(f)
            x = x.astype(np.float64)
            x = x if x.ndim == 1 else x.mean(1)
            x = signal.resample_poly(x / np.abs(x).max(), SR // 300, sr // 300)
            self.lette[n] = signal.sosfiltfilt(signal.butter(2, 40, "high", fs=SR, output="sos"), x)
        return self.lette[n]

    def pezzo(self, dove, dura, lento=1.0, sotto=None, sopra=None, sfuma=0.6, attacco=True):
        """dura: secondi dopo il rallentamento. sotto, sopra: Hz, tiene solo quello che sta sotto o sopra."""
        x = self.intera(dove[0])
        a = int(dove[1] * SR)
        if attacco:
            da = max(0, a - int(0.04 * SR))
            qui = np.abs(x[da:a + int(0.05 * SR)])
            a = da + int(np.nonzero(qui > 0.22 * qui.max())[0][0])
        prima = int(0.0008 * SR) if attacco else int(0.012 * SR)
        a = max(0, a - prima)
        y = x[a:a + int(dura / lento * SR)].copy()
        y[:prima] *= np.linspace(0, 1, prima)
        if lento != 1:
            y = signal.resample_poly(y, int(round(lento * 100)), 100)
        if sotto:
            y = signal.sosfilt(signal.butter(2, sotto, "low", fs=SR, output="sos"), y)
        if sopra:
            y = signal.sosfilt(signal.butter(2, sopra, "high", fs=SR, output="sos"), y)
        n = int(sfuma * len(y))
        y[-n:] *= (0.5 + 0.5 * np.cos(np.linspace(0, np.pi, n))) ** 1.5
        return y / np.abs(y).max()


def somma(*strati):
    """(suono, quanto, dopo quanti secondi)"""
    y = np.zeros(max(len(x) + int(t * SR) for x, _, t in strati))
    for x, g, t in strati:
        k = int(t * SR)
        y[k:k + len(x)] += g * x
    return y


def materiali(q, dove):
    c = np.random.default_rng(1918)
    fra = c.uniform
    di = lambda lista, k: lista[k % len(lista)]
    conta = {}

    def fuori(nome, y):
        k = conta[nome] = conta.get(nome, -1) + 1
        scrivi(dove, f"{nome}_{k:02d}", y)

    for k in range(12):         # la tela tesa e verniciata: lo schiocco, lo strappo, il vuoto dell'ala dietro
        fuori("tela", somma((q.pezzo(di(RAMETTI, k), 0.035, fra(0.8, 1.1)), 0.75, 0), (q.pezzo(di(STRAPPI, k), fra(0.10, 0.17), fra(0.75, 0.95)), 0.80, 0.001),
                            (q.pezzo(di(CEPPO, k), 0.11, fra(1.2, 1.6), sotto=700), 0.55, 0)))
    for k in range(14):         # il longherone, la centina: una botta nel legno e le schegge
        botta = di(CEPPO, k // 2) if k % 2 else di(ASCIA, k // 2)
        fuori("legno", somma((q.pezzo(botta, 0.24, fra(0.7, 0.9)), 1.0, 0), (q.pezzo(di(RAMETTI, k), 0.09, fra(0.9, 1.3)), 0.75, fra(0.001, 0.004)),
                             (q.pezzo(di(RAMETTI, k + 3), 0.10, fra(0.8, 1.1)), 0.35, fra(0.03, 0.08))))
    for k in range(14):         # cofani, serbatoi, blocco motore: latta, ferro battuto
        base = [di(LATTA, k // 3), di(PALA, k // 3), di(LAMIERE[:3], k // 3)][k % 3]       # la barra di ferro no: suona come una campana
        fuori("metallo", somma((q.pezzo(base, fra(0.24, 0.36), fra(0.75, 0.95), sfuma=0.85), 1.0, 0), (q.pezzo(di(CHIODO, k), 0.05, 0.8), 0.7, 0)))
    for k, t in enumerate((3.20, 4.05, 4.75, 5.25, 7.20, 7.90, 8.45)):      # un lembo che si apre
        fuori("strappo", somma((q.pezzo(di(STRAPPI, k), 0.16, 1.1), 0.9, 0), (q.pezzo((13, t), fra(0.55, 0.95), fra(1.0, 1.35), attacco=False, sfuma=0.4), 0.85, 0.02)))
    for k in range(10):         # il legno grosso che cede: rami rallentati, un albero che va giù
        fuori("schianto", somma((q.pezzo(di(ASCIA, k), 0.32, fra(1.3, 1.8)), 0.8, 0), (q.pezzo(di(RAMETTI, k), 0.30, fra(2.0, 2.8)), 0.9, 0.002),
                                (q.pezzo(di(ALBERO, k), fra(0.6, 0.9), fra(0.8, 1.1), sopra=150), 0.6, 0.015), (q.pezzo(di(RAMETTI, k + 4), 0.25, fra(1.6, 2.4)), 0.65, fra(0.07, 0.16)),
                                (q.pezzo(di(RAMETTI, k + 7), 0.20, fra(1.3, 2.0)), 0.45, fra(0.2, 0.42))))
    for k in range(8):          # ferro e lamiera che cadono e si piegano
        fuori("lamiera", q.pezzo(di(LAMIERE, k), fra(0.8, 1.2), fra(1.15, 1.6), sfuma=0.8))
    for k in range(8):          # la cellula che batte in terra: un telaio di legno
        fuori("tonfo", somma((q.pezzo(di(SEDIA, k), 0.75, fra(1.5, 2.0), sfuma=0.7), 1.0, 0), (q.pezzo(di(CEPPO, k), 0.3, fra(2.2, 2.8), sotto=500), 0.6, 0)))
    for k in range(8):          # una palla nella terra: un colpo sordo, briciole
        fuori("terra", somma((q.pezzo(di(SEDIA, k), 0.10, fra(0.8, 1.1), sotto=1300), 1.0, 0), (q.pezzo(di(STRAPPI, k), 0.06, 0.9, sotto=3500), 0.35, 0.004)))
    for k, (t, dura, lento) in enumerate(((0.13, 0.30, 0.8), (0.40, 0.32, 0.8), (0.13, 0.24, 0.6), (0.40, 0.26, 0.6), (1.60, 0.28, 0.7), (1.17, 0.26, 0.7))):
        fuori("goccia", q.pezzo((1520, t), dura, lento, sfuma=0.8))         # lo zampillo di una palla
    for k, (t, dura, lento) in enumerate(((0.13, 2.6, 1.0), (0.13, 3.0, 1.3), (0.40, 2.6, 1.15), (0.40, 3.0, 1.45))):
        fuori("acqua", q.pezzo((1520, t), dura, lento, sfuma=0.6))          # la colonna che si alza e ricade
    for k in range(10):         # il legno sotto sforzo
        fuori("rametto", q.pezzo(di(RAMETTI, k), 0.07, fra(1.2, 1.9), sfuma=0.8))
    return conta


def main():
    radice, dove = Path(sys.argv[1]), Path(sys.argv[3])
    dove.mkdir(parents=True, exist_ok=True)
    print("vicino", registrati(radice, dove, VICINI, "vicino", 0.42, 0.25))
    print("largo", registrati(radice, dove, LARGHI, "largo", 1.15, 0.75))
    print("boato", registrati(radice, dove, BOATI, "boato", 1.9, 1.2, 3.4))
    print(materiali(Colpi(sys.argv[2]), dove))


main()
