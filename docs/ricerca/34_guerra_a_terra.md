# 34. La guerra a terra: cannoni, granate, carri

Scritto il 27/12/2026. Prima tappa di un piano in cinque (artiglieria e rifornimenti; comandi che decidono; linea che si muove; classifica e bollettino). Segni: **[F]** fonte, **[C]** calcolato, **[S]** stima dichiarata, **[M]** misurato nel gioco.

## 1. Che cosa c'era prima

Le batterie sparavano a tempo casuale e le granate cadevano a caso attorno a chi volava. Le colonne esistevano solo quando erano il compito. Un deposito bruciato lasciava il buco e nient'altro.

## 2. Che cosa dicono le fonti

| Che cosa | Dato | Fonte |
|---|---|---|
| Pezzi nel giugno 1918 | circa 7.000 alleati, 6.830 austro-ungarici | [F] S1 |
| Colpi italiani nella battaglia | 3.526.000, circa 350.000 al giorno | [F] S2 |
| Munizioni austro-ungariche | dieci milioni di colpi al fronte e altrettanti nei depositi, ma «molto limitate» per un'offensiva lunga | [F] S1 |
| Inizio del fuoco, 15 giugno | tre del mattino; la risposta italiana dopo pochi minuti, o già prima | [F] S1, S3, S4: **gli orari non concordano** |
| Piano di fuoco | due ore di gas, tre di efficacia | [F] S5 |
| Passerelle | circa 60 ponti; battute senza sosta da cannoni e aerei | [F] S1 |
| Piena del Piave | il 18 giugno porta via gli ultimi passaggi | [F] S3 |
| Treni di rifornimento | 29 il 16 giugno, poi pochi e irregolari | [F] S5 |
| Ottobre 1918 | 7.750 pezzi italiani | [F] S6 |
| Come si trova una batteria | vampe osservate da più posti; misura del suono, circa l'80 % delle posizioni | [F] S7, S8 |

**Non trovato**, e quindi stimato: colpi al giorno di un pezzo nei mesi quieti, orari e lunghezza delle colonne, ferrovie leggere, quanti ponti furono spezzati, quanta parte del fuoco era di notte.

Fonti, lette il 27/12/2026. S1: [Battaglia del solstizio](https://it.wikipedia.org/wiki/Battaglia_del_solstizio). S2: battagliadelsolstizio.it, «L'artiglieria e la battaglia del Solstizio» (letta solo in estratto). S3: [Second Battle of the Piave River](https://en.wikipedia.org/wiki/Second_Battle_of_the_Piave_River). S4: musei.difesa.it, «Secret War», p. 104. S5: *Austria-Hungary's Last War*, vol. 7, pp. 922–925, austria-forum.org. S6: [Battaglia di Vittorio Veneto](https://it.wikipedia.org/wiki/Battaglia_di_Vittorio_Veneto). S7: awm.gov.au/wartime/84. S8: army.mil/article/184559.

## 3. Come funziona

`nucleo/guerra.hpp`, `guerra.cpp`, `convogli.cpp`. Tutto nasce dal seme del fronte e dai fatti scritti nel diario: stesso seme e stessi voli, stessa guerra.

- **Postazioni.** Ogni batteria e ogni deposito della carta ha un nome stabile, una scorta, pezzi fuori uso, e un numero da 0 a 1 che dice quanto il nemico sa di lui.
- **Ordini di fuoco.** Ogni giorno ogni batteria ha i suoi: disturbo sulle strade di notte, trincee, controbatteria su chi è conosciuto e a tiro, sbarramento, preparazione, passerelle. La quantità dipende dal periodo e da quello che resta.
- **Farsi trovare.** Contano le lastre dei ricognitori, i palloni se l'aria è chiara, e le proprie vampe. Una batteria nota può traslocare di notte fra 420 e 1.300 metri; restano le piazzole vuote.
- **Scorte.** I treni riempiono i depositi, i depositi le batterie. Se un deposito perde più di un terzo delle cataste, le sue batterie restano **tre notti** senza carri, poi ne trovano un altro [S].
- **Colonne.** Dal deposito alla batteria per le strade maestre, col percorso più breve che non esca dalla propria parte né si avvicini a meno di 1.100 m dalla linea. Partono col buio; in battaglia anche di giorno. Un carro porta 90 granate, un autocarro 160 [S].
- **Treni.** Ogni ferrovia, dalle due parti, fino a 7 km dalla linea.

In volo si vedono gli ordini veri: la vampa alla batteria, i secondi di volo, lo scoppio dov'era diretto. I tiri lontani vanno avanti lo stesso, e chi arriva a sbarramento cominciato lo trova già in corso.

## 4. Che cosa cambia chi vola

| Azione | Effetto |
|---|---|
| Bombe o colpi su una batteria | pezzi fuori uso; se ne riparano circa 0,1 al giorno |
| Deposito colpito | granate perdute, batterie senza carri per tre notti |
| Carri, autocarri, vagoni fermati | quello che portavano manca al deposito |
| Tiro diretto bene | la batteria nemica perde pezzi |
| Passerella spezzata | non si passa per ore |
| Lastre riportate a casa | batterie e depositi letti diventano bersagli |

Conta solo quello che hanno fatto le armi di chi gioca: un danno trovato già fatto, o fatto da altri, non viene attribuito. Gli ordini per dirigere il tiro indicano ora una batteria nemica che c'è davvero.

## 5. Misure

| Che cosa | Nel gioco [M] | Vero |
|---|---|---|
| Colpi italiani per pezzo, dieci giorni di giugno | circa 500 | 503 [C da F] |
| Scorta austro-ungarica per pezzo, 20 giugno | 69 su 170 | «molto limitate» [F] |
| Batterie austro-ungariche a secco, fine ottobre | circa 130 su 200 | — |
| Un deposito bruciato il 14 giugno, dopo quattro giorni | le sue 14 batterie sommano 664 colpi per pezzo, invece di 1.048 | — |
| Fisica di un quadro, alba del 15 giugno | 0,35 ms | — |
| Un anno di guerra a terra | 1,5 s, di cui 0,5 all'avvio | — |

Nella prima stesura il deposito bruciato non cambiava niente: le batterie passavano a un altro la notte stessa. L'ha trovato una prova, e da lì vengono le tre notti.

*(Dal 27/12/2026 bersagli e quantità dei tiri dipendono anche da quello che vuole il comando del settore: [dossier 35](35_comandi.md).)*

## 6. Che cosa manca, detto chiaro

- *(Fatto il 27/12/2026: la linea si muove, [dossier 36](36_linea_mobile.md); classifica unica e bollettini, [dossier 37](37_classifica_e_bollettino.md).)*
- Le colonne portano solo granate: niente viveri, acqua, fanteria, feriti.
- Le colonne in marcia non si leggono sulle lastre: quando la lastra è asciutta sono altrove.
- Le posizioni di batterie e depositi sono inventate, nei luoghi dove potevano stare.
- Un volo riletto dal disco rifà le retrovie dalla carta: una batteria che aveva traslocato può comparire al posto vecchio.
- Le passerelle di giugno e ottobre contano nella guerra, ma in volo se ne vede una solo quando è il compito.
- La strada dal deposito alla strada maestra, e da questa ai pezzi, non si percorre: la colonna comincia e finisce sulla strada.
