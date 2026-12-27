# 32. Ambulanze e ospedali da campo

Appunti, fonti e conflitti: [31b](31b_sanita_appunti.md). Qui c'è quello che è finito nel gioco. **[F]** fonte, **[S]** stima, **[M]** misurato.

## 1. L'autoambulanza Fiat 15 ter

`data/mezzi/fiat_15ter_sanita.toml`. Motore, larghezza e passo sono [F]; carrozzeria, altezze, ruote e pesi dei pezzi [S], proporzionati sulla fotografia di Castions di Strada (giugno 1915).

- Furgone chiuso con prese d'aria a persiana [F, fotografia].
- Croce in un disco sui fianchi e dietro, riquadro bianco sul tetto [F: camion di un'ambulanza chirurgica, maggio 1916]. Il disco fa circa mezzo metro, il riquadro un metro e mezzo [S].
- Nella colonna italiana sta in coda, a una trentina di metri [S]: le sezioni di sanità seguivano le truppe [F].
- **Nessuna ambulanza a motore austro-ungarica**: marca e aspetto non si sono trovati.

## 2. L'ospedale

`Retrovia` di tipo ospedale, in `engine/nucleo/src/retrovie.cpp`.

| Che cosa | Da dove |
|---|---|
| villa con barchesse, tende nel parco | modello dell'ospedale 211 di Fauglis [F] |
| tenda di corsia 9 × 11 m, croce al centro del tetto | mod. 1911 della Croce Rossa [F] |
| tenda di medicazione grigia | mod. 1914 [F] |
| pennone con bandiera nazionale e della Croce Rossa | Ginevra 1906, artt. 18–21 [F] |
| Montebelluna, n. 184 | [F, solo da estratto] |
| Casella d'Asolo, n. 042 | [F]; la fonte non dà la data |
| Conegliano occupata | [F] |
| tutti gli altri | posto [S] |

Croci stese a terra sul Piave: non se n'è trovata prova, e non ci sono.

## 3. Le conseguenze

Ginevra 1906, artt. 6 e 7: le formazioni sanitarie si rispettano, finché non servono a danneggiare il nemico. Aia 1907, art. 27: risparmiarle per quanto possibile [F].

Chi le colpisce perde sei punti di merito e riceve una lettera del comando [S]. Processi ad aviatori per questo non ne abbiamo trovati, e nel gioco non ce ne sono.

Casi veri di ospedali colpiti dall'aria: Venezia, 14 agosto 1917; Mestre, fine gennaio 1918 [F].

## 4. Che cosa manca

Carri a cavalli per i feriti, posti di medicazione vicino alla linea, tende austro-ungariche documentate, tinte delle ambulanze.
