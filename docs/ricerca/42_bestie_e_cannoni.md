# 42. Bestie, cucine e cannoni di linea

27 dicembre 2026. Per la revisione 1.2. Sigle: [F] fonte, [C] calcolato, [S] stima, [M] misurato nel gioco.

## 1. I pezzi

| | 75/27 mod. 906 | 75/27 mod. 911 | 149/35 | 10 cm M.14 | 15 cm M.14 |
|---|---|---|---|---|---|
| Massa in batteria | 1.080 kg | 1.015 kg | 8.220 kg | 1.350 o 1.505 kg | 2.765 kg (M 14/16) |
| Canna | 2,25 m | 2,13 m | 5,72 m | 1,93 o 2,40 m | 2,09 m |
| Alzo | −10/+16° | −15/+65° | −10/+35° | −8/+50° | −5/+70° (M 14/16) |
| Direzione | 7° | 52° | 0° | 5,5–6° | 6° |
| Velocità iniziale | 502 m/s | 510 m/s | 651 m/s | 407 m/s | 336 m/s |
| Gittata | 6.800 m | 10.240 m | 16.500 m | 8.400 o 9.970 m | 8.760 m |
| Granata | 6,3 kg | 6,35 kg | 45,96 kg | 14 kg | 41 kg |
| Colpi al minuto | 4–6 | 4–6 | 1 | 6–8 | 1–2 |
| Freno | idraulico a molle | idraulico a molle, doppio | nessuno: rampe dietro le ruote | idraulico a molle | idropneumatico |
| Affusto | a coda unica | a code divaricabili | a cassa | a cassa | a cassa, due carichi |

Tutto [F] da en.wikipedia: Cannone da 75/27 modello 06, modello 11, Cannone da 149/35 A, 10 cm M. 14 Feldhaubitze, 15 cm schwere Feldhaubitze M 14. Dove ci sono due numeri la pagina stessa dà due valori.

Le pagine non danno: diametro delle ruote, altezza e larghezza dello scudo, altezza degli orecchioni, posizione del ricuperatore. Nel gioco sono misurate a occhio sulle fotografie di Wikimedia Commons [S]:
- 149/35: niente scudo, orecchie di lamiera alte, piastre attorno alle ruote, rampe di legno dietro;
- 75/27 e 10 cm: seggiolini davanti allo scudo ([F] per il 906, alcuni 911, il 15 cm);
- obici: ricuperatore sopra la canna.

## 2. Come sono entrati nel gioco

- `Pezzo`, `PezzoDiLinea`, `bocca_di`, `pezzo_di` in `nucleo/campo.hpp`. Il pezzo dipende da parte, numero e seme della batteria: figura, nome, gittata e peso della granata vengono tutti di lì.
- Pesanti: solo fra le batterie di quattro pezzi, 36 % di queste [S]. Al Solstizio 96 su 401 batterie vere [M].
- Nostre da campagna: 55 % mod. 906, 45 % mod. 911 [S]. Loro: 60 % 10 cm M.14, 40 % 8 cm M.5 [S].
- La vampa esce dalla volata, con l'alzo del pezzo. Il rinculo dura 0,9 s; quello del 149, che rincula tutto e torna giù dalle rampe, 3,2 s [S].
- Una bomba da più di 0,25 kg di esplosivo entro 22 + 26·∛kg metri manda i serventi al ricovero per 25–60 s: il pezzo tace [S]. Anche una raffica nella piazzola: 20 s [S].
- Le gittate della guerra simulata restano quelle del dossier 34: 6.800 e 10.500 m.

## 3. Cavalli, muli, cucine

- 160.728 quadrupedi il 28 maggio 1915 [F, dossier 29 §5]. Per il 1918, e per questo fronte, non trovato.
- File di sei animali alla corda in parchi, accampamenti, depositi e ospedali austro-ungarici. Nelle batterie nessuna [S].
- Muli in coda alle colonne di carri [S]. Cucine negli accampamenti e nei parchi: modello generico [S].
- Paura: aereo sotto i 70 m e a meno di 90 m di distanza, scoppio entro 25 + 35·∛kg metri. La colonna si ferma; un carro su dodici si rovescia [S].

## 4. Non trovato

Quante batterie di ciascun tipo stessero sul Piave nel 1918. Il numero di cavalli per batteria sul fronte italiano. Tempi di ritorno ai pezzi dopo un bombardamento.
