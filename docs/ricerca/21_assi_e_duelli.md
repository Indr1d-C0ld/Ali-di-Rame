# 21. Assi e duelli

25/12/2026. Come i piloti storici del [dossier 09](09_assi_gradi_tattiche.md) diventano avversari, con i loro segni e il loro modo di combattere.

Segni: [F] fonte, [C] calcolo, [S] stima, [L] lacuna. I fatti dei singoli scontri, con le contraddizioni fra le fonti, stanno nel dossier 09, §3.

**Fonti riviste per questa tappa** (Wikipedia, 25/12/2026): [Gräser](https://en.wikipedia.org/wiki/Franz_Gr%C3%A4ser), [Linke-Crawford](https://en.wikipedia.org/wiki/Frank_Linke-Crawford), [Udvardy](https://en.wikipedia.org/wiki/Ferdinand_Udvardy), [Bönsch](https://en.wikipedia.org/wiki/Eugen_B%C3%B6nsch), [Avet](https://en.wikipedia.org/wiki/Flaminio_Avet), [Scaroni](https://en.wikipedia.org/wiki/Silvio_Scaroni) ([it](https://it.wikipedia.org/wiki/Silvio_Scaroni)), [Ticconi](https://en.wikipedia.org/wiki/Romolo_Ticconi), [Fiala](https://en.wikipedia.org/wiki/Benno_Fiala_von_Fernbrugg), [Strohschneider](https://en.wikipedia.org/wiki/Ernst_Strohschneider), [Gruber](https://en.wikipedia.org/wiki/Kurt_Gruber_(aviator)), [Hefty](https://en.wikipedia.org/wiki/Friedrich_Hefty), [Nardini](https://en.wikipedia.org/wiki/Guido_Nardini), [Magistrini](https://en.wikipedia.org/wiki/Cesare_Magistrini), [Baracca](https://it.wikipedia.org/wiki/Francesco_Baracca).

## 1. Gli undici scontri

Dati in `data/duelli/duelli.toml`. In gioco ogni pagina dichiara le sue stime; com'era andata si legge dopo averlo volato.

| Data | Scontro | Dalle fonti [F] | Stimato da noi [S] |
|---|---|---|---|
| 29/11/1917 | Il SAML di Casa Tagli | tre Albatros della 42/J contro il SAML di Lioy e Montesi, presi prigionieri | ora, quota, rotta, chi era alla barra, il punto |
| 26/2/1918 | Gruber sul Melago | Gruber (Phönix) abbatte Ghislanzoni, attaccato da tre | ora, quota, chi erano gli altri due e su che aereo |
| 30/3/1918 | Jerrard su Mansuè | Jerrard, Carpenter ed Eycott-Martin; Fiala abbatte Jerrard, preso prigioniero | quota, posizioni, quanti fossero gli Albatros (ne mettiamo tre); l'attacco agli hangar non c'è |
| 17/5/1918 | La fine di Gräser | scorta un biposto della Flik 12; Nardini, Magistrini e Novelli della 91ª | quota, provenienza, tipo del biposto, SPAD VII e non XIII |
| 20/5/1918 | Udvardy sul Montello | giorno, luogo, Albatros contro Hanriot | tutto il resto |
| 24/5/1918 | La fine di Kiss | Kiss, Kirjak e Kasza contro Barker, Birks e Apps; vittoria di Birks | quota e posizioni; il tipo dell'aereo di Kiss, su cui le fonti si contraddicono; si torna a Feltre, perché Pergine è fuori carta |
| 19/6/1918 | L'ultimo volo di Baracca | la versione austro-ungarica: Kauer e Barwig sul 121.17, due SPAD, Baracca e Osnago ([dossier 27](27_phonix_c1.md)) | che si siano incontrati; quota, rotta, posizioni, segno sullo SPAD |
| 21/6/1918 | Barker, dal sole | la manovra, i tre Camel, la perdita di Dechant sul 153.88 | quota, quanti fossero gli Albatros |
| 25/6/1918 | Tre Hanriot su Mareno | Scaroni, Ticconi e Lega; cadono in due | quota, inizio, tipo del biposto; una fonte dice biposto, un'altra due caccia |
| 12/7/1918 | L'ultimo di Scaroni | Monte Tomatico, circa 4.000 m, colpito da dietro | ora, chi fossero i due avversari |
| 30/7/1918 | La fine del Falco | Linke-Crawford solo, due Hanriot dell'81ª, vittoria di Astolfi | ora, quota, il secondo Hanriot, dov'erano i compagni |

**Che cosa non si fa.** Non si sostituisce un aereo con un altro: se ne mancasse uno, la pagina lo elenca e dice quale. Oggi non ne manca nessuno di quelli scelti.

## 2. Il modo di combattere

Oltre ai sette tratti del carattere, tre maniere, scritte in `piloti.toml` solo dove una fonte le racconta:

| Maniera | Che cosa cambia nel volo | Di chi |
|---|---|---|
| `alto` | arriva più in alto, scende, spara, risale; niente giostra | Baracca, Baracchini, Kiss |
| `vicino` | non spara prima di una settantina di metri, e rompe più tardi | Scaroni, Baracchini, Barker in parte |
| `sole` | si avvicina dalla parte del sole | Barker |

Per tutti gli altri si ricava, attenuata (al più 0,35), da prudenza, coraggio ed esperienza [S]. La fisica e le informazioni sono le stesse di chi gioca.

**Misurato** [C], dieci voli di due minuti per caso, Hanriot, bravura 0,8, contro un bersaglio che vola dritto:

| Bersaglio | Maniera | Spara in media a | Più vicino, in media | Abbattuti |
|---|---|---|---|---|
| Brandenburg C.I | nessuna | 194 m | 161 m | 0 su 10 |
| Brandenburg C.I | `vicino` 0,9 | 62 m | 34 m | 4 su 10 |
| Albatros D.III | nessuna | 118 m | 57 m | 6 su 10 |
| Albatros D.III | `vicino` 0,9 | 60 m | 36 m | 7 su 10 |

## 3. I segni sugli aerei

Dipinti nel motore, sopra la livrea del reparto, che cede il posto ai segni personali. La forma del disegno è nostra; che cosa rappresenti e dove stesse viene dalle fonti, tranne dove è detto.

| Chi | Segno | Note |
|---|---|---|
| Baracca | cavallino a sinistra, grifone della 91ª a destra | colore discusso: forse in origine rosso [L]; qui nero |
| Ruffo di Calabria | teschio e tibie neri | |
| Brumowski | Albatros rosso, teschi bianchi | |
| Linke-Crawford | falco sui due fianchi; L sull'Aviatik di serie 138 | l'aereo della sua fine era un 115 |
| Gräser | civetta | posa e colori nostri [S] |
| Gruber | grande G | |
| Udvardy | 7 | |

## 4. La sfida libera

Un pilota si incontra solo nei giorni in cui era in un reparto del fronte e con l'aereo che quel reparto volava, se lo abbiamo costruito. L'aereo di chi gioca è uno dell'altra parte già arrivato a quella data. Lo scontro è inventato e la pagina lo dice. Il fronte vivo non registra niente: chi cade in un duello è ancora nell'albo.

## 5. Trovato strada facendo

- Chi spara solo da vicino, contro un biposto, voltava prima di arrivare a tiro: il tempo della passata scorreva anche da lontano. Corretto.
- Chi aveva vinto e tornava a casa poteva restare col dito sul grilletto fino a vuotare i nastri: il pilota automatico conservava l'ultimo comando. Corretto, e vale per tutto il gioco, non solo per i duelli.
