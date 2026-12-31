# Il rilievo: Montello, Grappa, Altopiano, Valsugana, Carso e Istria

Segni: **[F]** fonte, **[C]** calcolato, **[S]** stima dichiarata, **[M]** misurato nel gioco.

## 1. Da dove vengono le altezze

- SRTM della NASA, un secondo d'arco, missione dello Shuttle del febbraio 2000. Pubblico dominio **[F]**. Sei tessere: N45E011, N45E012, N46E011, N46E012, e dal 31 dicembre 2026 N45E013 e N46E013.
- Sono altezze di oggi. Cave, dighe e laghi artificiali fatti dopo la guerra ci sono; le cime scavate dalle mine nel 1916-18 sono già scavate.
- `tools/rilievo.py` ne fa `data/teatro/rilievo.bin`: una griglia ogni 100 metri, in ottavi di metro. Le tessere non stanno nel repo.
- `tools/rilievo_est.py` ci aggiunge il golfo di Trieste, il Carso e l'Istria, dalla 2.15.

## 1 bis. La parte orientale, dalla 2.15

- La griglia arriva a 13,99 gradi est e scende fino a 45,03 nord, sotto Orsera. Oltre, verso est, i monti proseguono specchiati, come a ovest **[S]**.
- I nodi di prima sono ricopiati tali e quali. Tre milioni di punti a caso danno le stesse quote e le stesse pendenze della 2.14, fino all'ultima cifra; sei campagne già cominciate arrivano a settembre 1918 con gli stessi uomini e gli stessi voli **[M]**.
- Dove il rilievo nuovo tocca il vecchio lo scarto è di mezzo metro in media e di 14 al massimo, assorbito in sei chilometri **[M]**.
- La pianura del Friuli si toglie come di là. Sul Carso e in Istria non ce n'è, e le quote si contano dal mare: Opicina 320 metri, Cocusso 644, Visignano 256 **[C]**.
- La costa del gioco è disegnata a mano e quella vera non ci combacia al metro. Per questo i primi trecento metri di terra sono piatti, e la falesia di Duino non c'è **[S]**.

## 2. Che cosa cambiamo

- **La pianura è a zero.** Si toglie la sua pendenza, che va dal mare ai 130 metri di Bassano. Le quote del gioco sono quindi sopra la pianura vicina: il Grappa perde circa cento metri **[C]**.
- **Le creste strette si smussano**, perché ogni punto è la media di un centinaio di metri.
- **A ovest di 11,01 gradi** non abbiamo dati. Il teatro finisce lì; per chi guarda da quella parte i monti proseguono specchiati, e non sono veri **[S]**.
- **I campi di montagna sono spianati**, con un raccordo di quattrocento metri **[S]**.
- **Strade, ferrovie e fiumi di montagna** passano per luoghi messi a mano **[S]**; fra l'uno e l'altro `tools/valli.py` cerca la via di minor fatica **[C]**.

## 3. La terra nella simulazione

- Fra i punti la superficie è fatta di triangoli. Sono gli stessi che si vedono, così le ruote toccano dove tocca l'occhio.
- I monti fermano lo sguardo, le pallottole, la contraerea e gli aerei. Il vento si conta dall'altezza sul suolo che c'è sotto.
- **Non c'è** il vento di valle, né il sottovento delle creste.

## 4. Come ci volano gli altri

- Una o due volte al secondo il pilota prova con la mente la rotta che vuole e altre trenta, ognuna con la sua virata. Tiene quella che non finisce contro la terra. Se nessuna passa, sale in tondo.
- Vicino al proprio campo guarda solo un chilometro e mezzo: in una valle i monti sono attorno a ogni giro.
- In asse ma troppo alto scende col motore al minimo, il rotativo a contatto tolto.

## 5. I campi

La direzione delle piste di montagna non è documentata. Seguono la valle, dov'è più libero l'avvicinamento **[S]**: Pergine 95°, Romagnano 75°, Ospedaletto 150°, Grigno 125°, Casona di Feltre 30° (gradi da est, antiorari). A Grigno, con poco vento, si arriva sempre dalla parte aperta.

## 6. Prove **[M]**

Atterraggio automatico da quattro direzioni in sette campi di montagna, aria calma: Phönix D.I, D.II e C.I, Albatros D.V, UFAG C.I, Brandenburg C.I e DFW C.V tornano interi. Hanriot e Pomilio non riescono a scendere abbastanza ripidi a Grigno e a Ospedaletto: non ci stettero mai, e il gioco non ce li manda.

## 7. Aperto

- Una fonte per la direzione vera delle piste.
- Il lago artificiale di Corlo e altri bacini nati dopo la guerra non sono stati tolti uno per uno.
- Vento di valle, teleferiche, trincee in roccia.

## Il campo molle e l'attacco in valle

Corsa fino a cinque metri di quota, prato asciutto e prato fradicio (fango 0,9), senza vento [M]:

| Aereo | asciutto | fradicio |
|---|---:|---:|
| R.E.8 | 414 m | 575 m |
| SAML S.2 | 320 m | 379 m |
| UFAG C.I | 392 m | 435 m |
| Pomilio PE | 316 m | 382 m |
| Hanriot HD.1 | 218 m | 234 m |

L'R.E.8 con le bombe non si stacca nemmeno in 700 metri. Per questo dal prato molle i biposto lasciano a terra le bombe che non servono al compito, e l'R.E.8 col fango oltre 0,65 non parte [S: le soglie].

Chi attacca un campo in una valle scende girandoci attorno a circa 650 metri, e conta solo le pareti vicine, come quando atterra. Prima girava largo, le pareti lo ributtavano in su, e sopra Grigno finiva contro il monte.

## Atterrare col vento di fianco

Il pilota automatico atterrava bene in aria calma, ma col vento di traverso i biposto si rompevano rullando: 36 volte su 160 fra dieci modelli, con un vento da 2,4 a 4,9 m/s [M]. A coda bassa l'ala è quasi in stallo: un soffio di fianco ne fa scendere una, l'alettone dato contro la fa stallare di più, e la punta tocca terra.

Adesso il pilota di un biposto fa come si fa davvero: posa le ruote, tiene la coda alta finché l'ala porta, usa il piede con decisione, e solo dopo tira la barra al petto. Venti aerei, quattro venti, quattro direzioni, prato asciutto e fradicio: 640 atterraggi, nessun pezzo perso [M].

Il pattino di coda del DFW è stato alzato di conseguenza: 9 gradi a terra, come SAML e Brandenburg [S].

## Quattro difetti trovati volando sull'Altopiano

- **Appeso a mezz'aria.** Chi aveva aspettato sul prato col motore al minimo e poi tornava planando con l'elica ferma restava bloccato a qualche metro da terra, e la missione non finiva più. Il gioco contava la quiete sul prato e non la azzerava in volo. Il difetto c'era già nella 1.4.0.
- **Il muso nel fango.** Nel prato molto fradicio il Phönix D.II, partendo, metteva l'elica a terra. Ora il pilota automatico tira la barra appena il muso scende.
- **Addosso al compagno.** Due che si affiancavano piano, senza venirsi incontro, non si scansavano. Ora sotto i diciotto metri uno sale e l'altro scende.
- **L'inseguimento senza fine.** Il capopattuglia inseguiva chi scappava fino a novanta chilometri dall'obiettivo, e la missione non si chiudeva. Ora, lontano dal posto dell'ordine, chi se ne va si lascia andare.
