# 26. Il carico e il peso

Legenda: **[F]** fonte, **[C]** calcolato, **[S]** stima, **[M]** misurato nel simulatore.

F6, dalla scrivania degli ordini o dalla carriera, apre il foglio di carico.

## 1. Che cosa si sceglie

| Voce | Da, a | Note |
|---|---|---|
| Benzina | 30–100 % dei serbatoi | di regola è il pieno, tranne Caproni e Camel, che partono con meno |
| Nastri delle armi fisse | 25–100 % | un nastro vuoto pesa ancora la cassetta, un quinto del totale [S] |
| Colpi dell'osservatore | 25–150 % | con la Revelli a caricatori interi |
| Pallottole | di regola, ordinarie, perforanti, traccianti, incendiarie | incendiarie dal giugno 1917 [S] |
| Bombe | i carichi storici di quell'aereo | in carriera le decide chi comanda una pattuglia |
| Chi pilota | 60–100 kg, vestito | |

Limiti: nessuna fonte trovata descrive quanta libertà avesse davvero un pilota. Che si potesse partire con meno benzina o meno colpi è una scelta di gioco ragionevole, non un fatto documentato [S]. Le miscele dei nastri sono stime.

## 2. Che cosa cambia

Niente di aggiunto a mano: ogni chilo sta nel suo pezzo, e la fisica del volo fa il resto. Cambiano corsa, stacco, salita, tangenza, carico di rottura e **baricentro**. In volo i nastri si alleggeriscono sparando, i serbatoi consumando.

Il foglio fa i conti con le stesse equazioni del volo, in aria tipo. La corsa sull'erba e l'autonomia sono formule semplificate [S].

## 3. Dal pieno a mezzo serbatoio, senza bombe [M]

| Aereo | Peso, kg | Corsa, m | A 2.000 m, minuti | Tangenza, m | Baricentro, cm |
|---|---|---|---|---|---|
| Hanriot HD.1 | 606 → 576 | 83 → 72 | 6,4 → 5,9 | 6.501 → 6.856 | −2,0 |
| Albatros D.III (Oef.) | 987 → 951 | 105 → 99 | 6,3 → 5,9 | 5.702 → 5.966 | +1,1 |
| SAML S.2 | 1.405 → 1.351 | 149 → 133 | 11,1 → 10,1 | 4.428 → 4.735 | −0,8 |
| Brandenburg C.I | 1.254 → 1.193 | 119 → 114 | 8,2 → 7,5 | 5.426 → 5.795 | −0,8 |
| Caproni Ca.3 * | 3.187 → 3.068 | 168 → 149 | 15,5 → 14,2 | 3.919 → 4.211 | −4,2 |
| Brandenburg notturno | 1.363 → 1.299 | 142 → 125 | 9,6 → 8,7 | 4.850 → 5.217 | −0,9 |
| Aviatik D.I | 856 → 821 | 91 → 86 | 4,5 → 4,2 | 6.521 → 6.797 | +1,8 |
| UFAG C.I | 1.155 → 1.098 | 212 → 185 | 8,7 → 7,6 | 4.075 → 4.480 | −0,5 |
| SPAD VII | 710 → 674 | 74 → 64 | 4,6 → 4,2 | 6.465 → 6.827 | +0,8 |
| SPAD XIII | 862 → 821 | 91 → 84 | 4,9 → 4,6 | 6.313 → 6.656 | −0,2 |
| Phönix D.I | 953 → 910 | 179 → 151 | 6,5 → 6,0 | 5.922 → 6.254 | +0,2 |
| Sopwith Camel * | 665 → 640 | 78 → 69 | 6,1 → 5,8 | 6.261 → 6.514 | +3,2 |
| Phönix C.I | 1.247 → 1.196 | 190 → 176 | 9,8 → 8,9 | 4.692 → 5.012 | −1,1 |

\* parte già con i serbatoi non pieni; il confronto è fra il carico di regola e metà della capienza. Baricentro: + avanti, − indietro.

La velocità massima cambia di uno o due chilometri all'ora: la fanno resistenza e motore. È la salita che paga il peso.

## 4. Conseguenze

- Mezzo serbatoio pesa meno, ma sopra la benzina c'è vapore: bucato lì, prende più in fretta (dossier 07).
- Traccianti e incendiarie cadono prima delle ordinarie, e il tiro si corregge male da lontano.
- In un'arma rovente l'incendiaria può accendersi nella canna.
- Il foglio avverte se la benzina non basta per la rotta con mezz'ora di riserva.

## 5. Nel codice

`nucleo/src/allestimento.cpp` (regole e conti), `app/carico.cpp` (il foglio), `test/prove_carico.cpp`.
