# Dossier 15. Il Caproni Ca.3 nel simulatore

Le notizie storiche stanno nel [dossier 10, §2.1](10_aerei_equipaggi.md); le sigle delle fonti (A1, A24, A25, A26) sono le sue. Qui c'è come sono diventate un aereo che vola, e che cosa è stima. Segni: **[F]** fonte, **[C]** calcolo, **[S]** stima, **[M]** misura sul disegno.

## 1. Che cosa cambia rispetto agli altri quattro

- **Tre motori** indipendenti. Ognuno ha elica, olio, acqua, radiatore, carburatore, temperatura e guasti suoi. Si comandano insieme o uno alla volta (tasto Y).
- **Quattro uomini**: osservatore a prua, due piloti affiancati, mitragliere in piedi sopra il motore centrale. Ognuno ha un corpo, un peso, un punto di vista e delle ferite.
- **Tre corpi**: la navicella, corta, e due travi che portano la coda. Spezzare una trave non è spezzare una fusoliera: resta l'altra, storta.
- **166 pezzi** e 53 fra funi e tubi; le ali sono in cinque sezioni.

## 2. Le prestazioni

| | Storia | Banco | |
|---|---|---|---|
| Peso al decollo | 3.312 kg [F A1] | 3.437 kg senza bombe | quattro uomini, armi e 480 l di benzina |
| Velocità massima al suolo | 137 km/h [F A1] | 134 | |
| 1.000 m | 8 min [F A1] | 8 min | è il valore su cui si è tarato il rendimento |
| 4.000 m | 40 min [F A1]; 65 il Ca.36 | 88 min | **più lento del vero** |
| Tangenza | 4.100 m [F A1] | circa 4.200 | |
| Stallo | 73 km/h a 3.312 kg [C dalla replica, A25] | circa 75 | |

Il tempo ai 4.000 metri non torna. Con una sola curva di potenza non si riesce ad avere insieme gli otto minuti ai mille metri, la tangenza giusta e i quaranta minuti ai quattromila. Le fonti stesse danno due prove che non si accordano (8 e 40 minuti, 13 e 26). Si è scelto di tenere giuste la salita bassa e la tangenza, che sono quelle che si usano qui.

**Con un motore fermo** [C]: col carico di partenza la salita è nulla verso i 1.400 metri. Da più in alto si scende piano fin lì. Con un motore laterale fermo si tiene la rotta con un decimo di timone. Con due motori fermi si scende di 1,2–1,6 m/s: da 600 metri si resta in aria sette od otto minuti.

Un motore a cui si è tolto il contatto riprende finché l'elica gira. Quando si è fermata, in volo non riparte: serve un uomo che la lanci.

## 3. I comandi

Alettoni, equilibratore e timoni sono grandi e senza compensazione. Il momento di cerniera cresce con l'area per la corda [C]. Un uomo solo arriva al 50, 58 e 73 % di quello che farebbe su un caccia [S]; il volante fa un terzo di giro e la risposta tarda di 0,22 s [S].

Quando il primo pilota è ferito, il secondo prende il volante. Se i due sono in forze, tirano in due.

## 4. L'equipaggio

- **A prua** si sta seduti in crociera. Quando si vede un nemico ci si alza in 0,9 s e si resta in piedi 12 s dopo l'ultimo avvistamento [S]. Seduti si spara poco verso l'alto; in piedi quasi dappertutto, ma si copre la vista ai piloti.
- **A poppa** si sta in piedi nella gabbia di tubi. L'ombra da cui attaccare è sotto e dietro: ala inferiore, travi, piano di coda largo sette metri.
- **Le bombe** le sgancia l'uomo di prua, da un foro nel pavimento [S]. L'unico traguardo documentato, un «tipo E», stava fuori, sul fianco destro.
- Da poppa non si può battere sulla spalla di chi pilota: c'è di mezzo il motore.
- Nell'albo finiscono l'osservatore e il secondo pilota, presi dal reparto e chiamati per nome. Il mitragliere-motorista era un soldato: l'albo tiene piloti e osservatori, e lui compare solo nel rapporto.

## 5. L'automatico

- Con un motore andato e le bombe a bordo, di là dalle linee le butta e torna.
- Sul bersaglio corregge: ogni passata misura di quanto la caduta era fuori di lato, e la seguente ne tiene conto. Dopo ogni passata si accontenta di 5 m in più. Alla sesta torna a casa comunque [S].
- Senza motori sceglie un campo e ci plana. Tre tonnellate e mezzo su un prato con le siepi: di solito l'aereo è da demolire, gli uomini spesso no.

## 6. Le stime dichiarate

- Divisione del peso vuoto fra i pezzi; inerzia dei motori; 24 l d'acqua per motore; rendimento 0,53; giri 1.400.
- Fattore negativo 1,9 g; velocità di rottura in picchiata 215 km/h; giunto fra navicella e piano 350 kg/m²; ali che si flettono di 5 cm per g.
- Posizione di serbatoi e radiatori, presa dalle fotografie di un Ca.36 al museo di Dayton, che è un aereo successivo.
- **Il cruscotto**: le fonti nominano bussola, contagiri e manometro della benzina, e basta. Il pannello d'alluminio fiorettato, la disposizione dei tredici quadranti, le tre manette fra i sedili e il passaggio carponi verso prua sono ricostruzione. Il volante grande e i sedili affiancati sono documentati. Non c'è parabrezza.
- Tinta della livrea notturna; numero Ca 4177; colore dei montanti.
- Ordine d'avviamento: centrale, sinistro, destro.
- Padova come campo anche prima del 4 gennaio 1918; pista orientata a 30°.
- Rumore: 20 % in più per ogni motore oltre il primo.

## 7. Prove

`test/prove_trimotore.cpp`, dieci casi: com'è fatto, un motore escluso e due, il motore che si riprende, il motore in fiamme, l'uomo di prua, il secondo pilota, i tre posti in gioco, l'avviamento a Padova, il disegno della cabina, i nomi nell'albo.

Nei voli di prova all'automatico, 27 maggio e giorni vicini: su quattro bombardamenti delle retrovie tre ritorni; su sei incursioni sui ponti cinque bersagli colpiti e cinque ritorni. Il sesto è un esempio di come cade un Caproni: una scheggia incrina il longherone di un'ala a 185 secondi, la spaccatura si allarga a 258, il legno scricchiola a 317, e un secondo dopo l'ala destra cede.

## 8. Che cosa manca

- Il volo in formazione, che per i Caproni era la regola di giorno.
- Il carico con le bombe da 260 mm e le incendiarie da 162: il gioco porta dieci bombe da 25 kg.
- Il Ca.5 e il Ca.4.
