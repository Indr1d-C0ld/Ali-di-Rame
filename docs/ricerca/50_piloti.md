# I piloti: figure, scelte, pattuglia, chi è vinto, gesti

28 dicembre 2026, per la versione 2.3. Che cosa sapevano fare i piloti, come si organizzavano, come trattavano chi era già battuto, e come tutto questo è diventato regole del gioco.

Segni: **[F]** fonte, **[C]** calcolato, **[S]** stima o scelta nostra, **[M]** misurato nel gioco.

Lo stato di partenza, l'istruzione di Piccio del 6 giugno 1918 e la tavola dei segnali stanno nel [dossier 48](48_dopo_il_trailer.md), ai paragrafi 4, 5 e 6.

## 1. Le figure

La fonte principale è il manuale di H. Barber, *Aerobatics* (1918), letto nella parte sulle figure. Barber è inglese; per l'Italia c'è O. Cavara, *Voli di guerra* (1918), che racconta le prime acrobazie sui caccia di una stazione di idrovolanti.

| Figura | Come si faceva **[F]** | A che cosa serviva **[F]** |
|---|---|---|
| Scivolata | ala bassa, piede basso, il muso fra l'orizzonte e la planata; si perde quota senza prendere velocità | scendere in fretta, di solito per atterrare |
| Vite | motore al minimo, piede a fondo, barra indietro; si esce coi comandi al centro e la barra avanti | Barber la indica come discesa rapida e fuga sicura; Bishop racconta di avversari che la usavano per andarsene |
| Immelmann | virata stretta in salita, in cima piede basso e barra indietro | contro chi insegue alla stessa altezza: ci si ritrova dietro a lui, e più in alto |
| Rovesciata | muso all'orizzonte, inclinazione decisa, piede basso; arrovesciati, si toglie motore e si esce come da un looping | Barber non ne dà un uso in combattimento |
| Looping | si picchia fino a un quarto più della velocità normale, poi si tira senza strappare | Bishop, con uno in coda, si rovesciò con un looping a metà: l'altro gli passò sotto |
| Tonneau | come la rovesciata, ma col motore, fino a tornare dritti | nessuno dichiarato |

- L'**Immelmann** di allora è una virata in salita col piede, non il mezzo looping con mezzo tonneau che oggi porta quel nome.
- La **vite** andava imparata in alto: Barber vuole gli allievi fra 3.000 e 5.000 piedi, e mai sotto 2.000 finché non sono esperti.
- Cavara cita in quest'ordine virate, spirali, vite, poi rovesciamenti, looping e tonneau, che i piloti si scambiavano come segreti; le acrobazie, dice, sono sicure sopra i 500 metri.
- Foglia morta e ruota: Barber le descrive e le dichiara senza utilità pratica. Nel gioco non le fa nessuno.

**Nel gioco** (`nucleo/src/manovra.cpp`). Ogni figura è una sequenza di comandi veri sulla fisica vera: nessuna rotaia. Servono abilità, velocità e quota **[S]**:

| Figura | Mano richiesta (0–1) | Velocità, in volte lo stallo | Quota sul terreno, m |
|---|---|---|---|
| scivolata | 0,15 | 1,15 | 180 |
| vite | 0,25 | qualunque | 520 |
| Immelmann | 0,42 | 1,70 | 160 |
| rovesciata | 0,50 | 1,10 | 420 |
| looping | 0,58 | 2,05 | 330 |
| tonneau | 0,68 | 1,40 | 240 |

La quota cresce per gli aerei che stallano più veloci. Chi prova una figura più grande di lui strappa la barra, sente tardi lo stallo e usa male il piede: la sbaglia, perde quota, qualche volta si avvita.

## 2. Come scelgono

Prima c'era una catena di condizioni, sempre nello stesso ordine. Adesso ogni pilota confronta le mosse che conosce (`nucleo/src/mosse.cpp`): virata stretta, forbice, picchiata, nube, verso i compagni, scivolata, vite, Immelmann, rovesciata, looping, tonneau.

Contano **[S, salvo dove è detto]**:

- quanto è vicino l'altro, quanto corre, se sta sopra o sotto;
- quale dei due aerei gira più stretto e quale corre di più;
- quota, velocità, ferite, motore, ali che cedono;
- una nube o un compagno a portata;
- il **carattere**: il prudente preferisce andarsene, il coraggioso tenta anche ciò che non sa fare del tutto;
- l'**esperienza**: quante figure si conoscono e quanto si sbaglia a giudicare;
- la **disciplina** dei giovani: Piccio vietava loro di fuggire in picchiata diritta, in scivolata o in vite **[F]**, e chi è disciplinato obbedisce;
- la **delusione**: una mossa appena fallita non si ripete subito.

Mai coi biposto e coi grandi. Mai con un'ala che scricchiola.

### Misure [M]

- **L'abilità adesso conta.** Camel contro Camel, mano 0,85 contro 0,30: 16 vittorie a 6. All'inizio dei lavori era 2 a 12: il pilota bravo tirava oltre quello che l'ala reggeva e il novellino, più dolce, gli girava dentro. Con l'Hanriot, che perdona molto, i due restano quasi pari: 13 a 11.
- **Quanto rende una figura a chi si difende**, in un punteggio nostro di posizione (prima e dopo): looping +1,36, Immelmann +1,05, rovesciata +0,63, forbice +0,33, virata +0,22, tonneau −0,27. Looping e tonneau hanno solo quattro casi ciascuno: indicano, non provano.
- **Le figure da sole non fanno vincere**: fra due piloti uguali, chi le conosce ne vince 16 contro 23 su 192 scontri, dentro il caso.
- **Ci si scontra ancora**: da 1 a 8 volte su 48 duelli stretti, secondo gli aerei e l'esperienza.

## 3. La pattuglia

Da Piccio **[F]**: decide il capo; si sceglie il bersaglio più staccato dagli altri; prima del volo si dice chi resta in quota; il vice è stabilito; dopo lo scontro ci si riforma. Nel gioco (`nucleo/src/tattica.cpp`), una volta al secondo:

- il **capo** sceglie il più isolato e dà il segnale: le ali, oppure la pistola Very se i suoi sono sparsi;
- il primo dei suoi resta a **coprire** 280 metri più in alto;
- un capo esperto, con quota e almeno due uomini, può mandare un'**esca** **[S]**;
- chi vede un amico con uno in coda può lasciare tutto per **liberarlo**; poi per mezzo minuto pensa a sé **[S]**. Bishop lasciò uno scontro per aiutare un vecchio compagno di scuola **[F]**;
- se il capo cade, il più bravo dei suoi prende il **comando**;
- finito lo scontro ci si **raccoglie**;
- chi perde un compagno se ne ricorda per il resto del volo: è il **rancore**, che pesa nel paragrafo 4.

Obbedisce chi ha visto il segnale. Gli altri fanno di testa loro.

In 14 sortite di prova: 23 attacchi ordinati, 18 coperture, 95 soccorsi, 18 successioni, 7 rese, 24 ritirate scelte, una sola raccolta e nessuna esca. L'esca è rara perché le condizioni sono strette **[M]**.

## 4. Chi è già vinto

Come si trattava un nemico che cade, plana senza motore o alza le mani? Le testimonianze lette dicono che **non c'era una regola sola**, nemmeno per lo stesso uomo.

| Chi | Che cosa racconta **[F]** |
|---|---|
| Boelcke, 6 luglio 1915 | Non è sicuro che il monoplano francese stia cadendo, perché una planata ripida può sembrarlo. Il pilota fa un gesto che Boelcke legge come resa; l'osservatore spara ancora trenta o quaranta colpi. I due a bordo muoiono |
| Richthofen, «Major Hawker» | Lo insegue a pochi metri da terra, sparando senza smettere, finché cade |
| Richthofen, «Le petit rouge» | Un Vickers in fiamme: per pietà lo costringe a scendere invece di finirlo, e poi deve scendere anche lui |
| Richthofen, «Erste Dublette» | Un equipaggio atterrato gli spara. Voß, sentito il racconto, dice che lui li avrebbe uccisi a terra; Richthofen osserva che non si erano ancora arresi |
| Richthofen, «Anti-Richthofen-Geschwader» | Scrive di non conoscere più perdono, e attacca di nuovo uno SPAD che cerca di atterrare |
| Richthofen, «Mein bisher erfolgreichster Tag» | Il primo inglese visto precipitare gli tornò in sogno a lungo |
| Bishop, cap. III | Punto d'onore della squadriglia: non abbattere un certo vecchio biposto tedesco, debole e innocuo; spaventarlo sì |
| Bishop, cap. IV | Sospetta che la vite dell'altro sia un trucco, lo segue giù e spara ancora |
| Bishop, cap. VI | Un avversario atterra intero, e lui rimpiange di non averlo distrutto |
| Mannock, diario, 13 luglio 1917 | Dopo una vittoria si sente un assassino |

Per il fronte italiano:

- **Baracca.** Un articolo di *Avvenire* (29 dicembre 2023), che riprende un libro del generale Manca e la testimonianza di Ruffo, racconta che parlò a lungo con un prigioniero abbattuto, si diede da fare per un osservatore ferito, volò con Ruffo senza sparare perché gli austro-ungarici potessero gettare una corona dove erano caduti i loro, e in una lettera del 17 settembre 1916 parlò di tornare a trovare un nemico ferito. È un racconto di seconda mano: gli originali non li abbiamo visti. La frase famosa sull'apparecchio e non sull'uomo si trova solo come «si racconta», e nel gioco non c'è.
- **Kiss.** Gli inglesi gettarono una corona per la sua morte **[F, Wikipedia]**.
- **Linke-Crawford**, 30 luglio 1918: colpito da due Hanriot mentre usciva da una vite **[F, Wikipedia]**. Uscire dalla vite con qualcuno sopra era il momento peggiore.

**Perché si continuava a sparare**, a leggere questi passi: il dubbio che fosse un trucco; la paura che tornasse; il bisogno di una vittoria riconosciuta; la rabbia per un compagno; l'inerzia di chi ha il dito sul grilletto. **Perché si smetteva**: pietà, regole non scritte, il colpo evidente, la quota, un altro nemico. L'elenco è una nostra lettura **[S]**.

### Nel gioco

Un avversario è **battuto** se brucia, ha perso un'ala, è senza motore o senza chi lo guida, oppure se da vicino si vede che alza le mani (`nucleo/src/resa.cpp`). Chi gli sta dietro ci mette da 0,4 a 1,3 secondi ad accorgersene e a decidere **[S]**. Poi:

- **lo lascia andare**;
- **lo segue giù senza sparare**, per esserne sicuro e perché la vittoria sia riconosciuta;
- **continua a colpirlo**.

Pesano l'accanimento, il rancore, la lunghezza della mischia, le raffiche sprecate, la disciplina, la resa vista. Resta sempre una parte di caso. Se l'altro si riprende, si ricomincia: la vite finta può funzionare.

L'**accanimento** viene dal carattere e da una parte personale che non si spiega **[S]**. Per le persone vere si scrive solo dove c'è una fonte: oggi per Baracca (`accanito = 0.05` in `data/reparti/piloti.toml`). Di Brumowski, Fiala, Ruffo e Scaroni non abbiamo trovato niente su questo punto, e per loro il gioco non afferma nulla.

Nessuno spara agli equipaggi già a terra. Il caso è documentato nelle parole di Voß; appartiene alla tappa sugli effetti delle armi.

## 5. L'ultima spiaggia

Chi è ferito o ha l'aereo che cede si domanda quanto gli resta e quanto manca alle proprie linee **[S]**:

- **quanto resta**: sangue, coscienza, ustioni, braccia, acqua, olio, motore, attacco delle ali;
- **quanto serve**: la distanza dalle linee alla velocità che l'aereo tiene ancora;
- il coraggioso si dà più tempo di quanto ne ha; il prudente scende prima;
- sopra i propri campi si scende volentieri; di là vuol dire prigionia, e qualcuno alza le mani.

Vale per nemici, compagni e biposto. Da lì in poi non c'è nessuna rete: prato, fossi, filari e buche sono quelli di chi gioca, e così la fisica dell'urto, il fuoco e le ferite. La mano peggiora con la debolezza e la vista annebbiata.

In 56 atterraggi di fortuna per caso **[M]**:

- motore fermo, pilota sano: muore fra il 5 e il 12 %;
- pilota ferito: fra il 7 e il 23 %;
- gli altri: illesi, feriti, rovesciati, aereo a pezzi; il fuoco è raro.

Fra piloti sani la bravura cambia poco il risultato: decide il terreno. È un limite del modello, oppure è vero; non abbiamo statistiche d'epoca per dirlo.

## 6. I gesti

I significati vengono dalla tavola del dossier 48, §6. Nel gioco:

| Gesto | Significato |
|---|---|
| ali dondolate | attacco, o attenti a me |
| Very rossa, bianca, verde | attacco; con me, raccolta; a casa. Convenzione nostra **[S]** |
| braccio alzato | attenti; oppure me ne vado |
| indice teso | nemico là; verso l'alto: copritemi |
| pugno in avanti | avanti |
| mano agitata | saluto |
| pollice rovesciato verso il motore | motore in avaria **[F: Cavara]** |
| mani alzate | resa **[S; un gesto simile in Boelcke]** |
| nastri ai montanti | qui c'è il capo **[F: Piccio]** |

- Il dondolio passa dagli alettoni; una stella Very sale, rallenta, va col vento e ricade. La vedono anche i nemici: chi non vi aveva visti può scoprirvi **[S]**.
- Li fanno i compagni, gli avversari e chi gioca, col proprio braccio sinistro: la mano lascia il gas e ci torna.
- **Braccia vere**: polso entro 70° in tutto il movimento, gomito mai chiuso sotto 32°, dita a tre falangi; sotto il bordo dell'abitacolo mano e gomito restano dentro la fiancata. Una prova automatica lo controlla in ogni istante, su quattro aerei, per tutti i gesti, visti da dentro e da fuori **[M]**.
- Le scritte che spiegano i gesti si spengono in *impostazioni → interfaccia*.

**Limite.** Per la caccia italiana è documentato il nastro; ali, razzi e braccia vengono da altri fronti. Per gli austro-ungarici non abbiamo trovato niente.

## 7. Che cosa manca

- Bishop dal capitolo VII in poi e il resto di Cavara, non letti per intero.
- L'episodio di Mannock del 22 dicembre 1917, McCudden e Rickenbacker sul trattamento dei vinti: non trovati in un testo leggibile.
- Fonti austro-ungariche dirette, su segnali e condotta.
- La condotta delle truppe a terra: è la 2.4.

## Fonti

- H. Barber, *Aerobatics*, 1918: [archive.org](https://archive.org/stream/cu31924022833382/cu31924022833382_djvu.txt)
- W. A. Bishop, *Winged Warfare*, 1918: [Gutenberg 75637](https://www.gutenberg.org/cache/epub/75637/pg75637.txt)
- O. Cavara, *Voli di guerra*, 1918: [Gutenberg 57977](https://www.gutenberg.org/cache/epub/57977/pg57977.txt)
- O. Boelcke, *An Aviator's Field Book*, 1917: [Gutenberg 30011](https://www.gutenberg.org/cache/epub/30011/pg30011.txt)
- M. von Richthofen, *Der rote Kampfflieger*, 1917: [Gutenberg 24572](https://www.gutenberg.org/files/24572/24572-h/24572-h.htm)
- P. R. Piccio, «Istruzione provvisoria», 6 giugno 1918, trascritta su [Il Fronte del Cielo](http://www.ilfrontedelcielo.it/files_5/59_caccia.htm)
- *Avvenire*, 29 dicembre 2023, [su Baracca](https://www.avvenire.it/agora/cultura/francesco-baracca-asso-dellaria-ma-anche-di-umanita_71969)
- Wikipedia: [Mannock](https://en.wikipedia.org/wiki/Mick_Mannock), [Kiss](https://en.wikipedia.org/wiki/J%C3%B3zsef_Kiss), [Linke-Crawford](https://en.wikipedia.org/wiki/Frank_Linke-Crawford)
