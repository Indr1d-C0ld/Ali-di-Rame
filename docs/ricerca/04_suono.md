# Dossier 04 · Il suono: aria, motori, eliche, tiranti, armi

Raccolto il 23/12/2026 leggendo le pagine citate. **[F]** fonte, **[C]** calcolo, **[S]** stima dichiarata. Le sigle proseguono quelle del [dossier 03](03_danno_cabine_rapporto.md).

**Dalla 2.1 gli spari, e dalla 2.4 colpi a segno, rotture, schianti e schizzi, partono da registrazioni vere** (CC0, `data/suoni/`): vedi in fondo. Tutto il resto si calcola: ogni suono nasce da ciò che la fisica ha appena calcolato: giri, coppia, cilindri vivi, vento, tiro di un cavo, energia di un urto. I livelli sono pascal veri all'orecchio, perciò un suono ne copre un altro perché è più forte, non perché qualcuno ha regolato un volume.

![Spettrogrammi](../immagini/spettri.png)

## L'aria

| Che cosa | Regola | Fonte |
|---|---|---|
| Velocità del suono | dalla temperatura in quota: 340 m/s a 15 °C, 325 a −10 °C | [C] |
| Quanto si perde per strada | ISO 9613-1, da temperatura, umidità e pressione | [F31] |
| Effetto Doppler | dalle velocità di chi suona e di chi ascolta | [C] |
| Ritardo | ogni suono viaggia; un aereo si sente com'era quando il suono è partito | [C] |
| Due orecchie | intensità, acuti e ritardo diversi, fino a 0,63 ms | [S] |

Assorbimento a 10 °C e 70 % di umidità, in dB per chilometro:

| | 250 Hz | 500 | 1000 | 2000 | 4000 | 8000 |
|---|---|---|---|---|---|---|
| Tabella ISO | 1,0 | 1,9 | 3,7 | 9,7 | 32,8 | 117 |
| Modello | 1,04 | 1,92 | 3,66 | 9,7 | 33,1 | 118 |

Uno scoppio a mille metri arriva dopo circa 2,9 secondi d'estate e 3,1 d'inverno, e ha perso gli acuti.

## I motori

- Ogni cilindro scoppia al suo turno, uno per uno. Nove cilindri rotativi: 1-3-5-7-9-2-4-6-8 [F32]. Quattro in linea: 1-3-4-2. Sei in linea: 1-5-3-6-2-4 [S], perché l'ordine dell'Austro-Daimler non l'ho trovato.
- Un cilindro perduto lascia un buco ogni due giri: il motore zoppica. Miscela povera, bronzine, surriscaldamento, biella e grippaggio hanno ciascuno il suo rumore, comandato dallo stesso numero che muove il guasto.
- Potenza dello scarico senza marmitta: Lw = 119 + 10 log₁₀(CV) decibel [F33].
- Spettro, in dB sotto il totale, a confronto con la tabella C-19 dello stesso manuale [F33]:

| | 63 Hz | 125 | 250 | 500 | 1000 |
|---|---|---|---|---|---|
| Tabella | 9 | 3 | 7 | 15 | 19 |
| Rotativo | 10 | 7 | 7 | 13 | 19 |
| In linea | 7 | 7 | 5 | 13 | 19 |

Fra lo scarico e il pilota si tolgono 8 dB per capotta e tavola [S].

## L'elica

La formula di Gutin, come la riporta la NACA [F34]. Elica di prova a due pale, 90° dall'asse, 9 metri:

| Ordine dell'armonica | 2 | 4 | 6 | 8 | 10 | 12 |
|---|---|---|---|---|---|---|
| Misurato (letto dalla figura 9a) | 100,5 | 95,5 | 94 | 86 | 86 | 80 |
| Modello | 99,7 | 97,8 | 94,5 | 90,7 | 86,5 | 82,1 |

Con due pale uguali le armoniche dispari si cancellano. Una pala scheggiata le libera, e si sente un colpo a ogni giro.

## I tiranti

Un filo nel vento canta a circa un quinto della velocità diviso il diametro [F35]. Un cavo da 5 mm a 108 km/h dà 1.200 Hz. Se la velocità raddoppia, la nota sale di un'ottava e la forza di 18 dB: per questo il fischio dei tiranti avvisa della picchiata. Ogni treccia ha il suo vento e il suo tiro, quindi le note sono vicine ma non uguali [S]. Un tirante tranciato manca al coro. La fune ritorta è contata 10 dB sotto il filo liscio della formula [S].

## Armi e scoppi

- **Bocca**: 1.600 Pa a un metro di fianco (158 dB). Le misure sulle armi portatili danno 150–165 dB di picco all'orecchio di chi spara [F36].
- **Palla che passa**: onda a N di Whitham [F37]. Più veloce del suono, schiocca prima che arrivi lo sparo. A 5 metri 144 dB per due decimi di millesimo. Sotto la velocità del suono non schiocca.
- **Granata**: pressione e durata secondo Sadovskij, come nel modello di danno. 0,45 kg a 50 metri fanno 157 dB.
- **Shrapnel**: la carica sfonda solo il fondello, 45 grammi equivalenti [S].
- Un corrispondente del 1916 rendeva lo scoppio con «woof, woof, woof» [F38].

## Colpi a segno

Dal pezzo colpito vengono materiale e nota [C, su misure del modello]:

| Materiale | Che cosa vibra | Nota |
|---|---|---|
| Tela | membrana tesa fra due centine; lacera o bagnata si allenta | più bassa se è rovinata |
| Legno | barra d'abete libera: 1,028 · h/L² · 4.820 m/s | 70–900 Hz |
| Cilindro | anello, 112 mm con parete di 5 | circa 1.000 Hz |
| Cavo che salta | corda col tiro che aveva | √(T/μ) / 2L |

Sopra il 55 % della resistenza di un giunto il legno scricchiola, sempre più spesso. È l'avviso prima della rottura.

## All'orecchio del pilota, in volo

| | Hanriot, 153 km/h | Albatros, 148 km/h | Hanriot in picchiata, 331 km/h |
|---|---|---|---|
| Scarico | 110 dB | 113 dB | 111 dB |
| Elica | 101 dB | 110 dB | 109 dB |
| Vento | 104 dB | 104 dB | 117 dB |
| Tiranti | 95 dB, 1.670 Hz | 93 dB, 1.600 Hz | 113 dB, 3.465 Hz |

Per gli abitacoli aperti una circolare americana indica livelli oltre 100 dB(A) [F39]. Misure per bande d'ottava dentro un abitacolo aperto non le ho trovate.

Chi ascolta si abitua al rumore, come un orecchio vero: i colpi oltre il doppio del fondo sono compressi. Uno scoppio vicino assorda per qualche secondo e lascia un fischio. Chi sviene smette di sentire.

## Stime da rivedere

Livello di ogni colpo a segno, del fuoco, della tela che sbatte, delle ruote, dei passi e del fronte lontano. Vento sul casco. Fischio della pressione nei serbatoi. Rumori del tavolo nel rapporto. Schermo della capotta. Direttività della vampa.

Nessuno ha ancora ascoltato con un orecchio esperto: i controlli sono formule, livelli e spettri.

## Fonti

- **[F31]** ISO 9613-1, [scheda della norma](https://www.iso.org/standard/17426.html) e [formule e tabelle](https://en.wikibooks.org/wiki/Engineering_Acoustics/Outdoor_Sound_Propagation)
- **[F32]** [The Truth About Rotaries](https://www.historynet.com/the-truth-about-rotaries.htm); [Vintage Aviation Rotary Engines](https://planeandpilotmag.com/vintage-aviation-rotary-engines-still-soaring-high/)
- **[F33]** TM 5-805-4 / UFC 3-450-01: [potenza dello scarico](https://buildingcriteria2.tpub.com/ufc_3_450_01/ufc_3_450_010135.htm), [tabella C-19](https://buildingcriteria2.tpub.com/ufc_3_450_01/ufc_3_450_010137.htm)
- **[F34]** Hubbard e Lassiter, [NACA RM L51C27](https://digital.library.unt.edu/ark:/67531/metadc58787/m2/1/high_res_d/19930086581.pdf), 1951
- **[F35]** Selfridge, Moffat, Avital, Reiss, [Creating Real-Time Aeroacoustic Sound Effects](https://pdfs.semanticscholar.org/345f/1f4b15366ad1be2dd083975d87cf579ea2b1.pdf), 2018
- **[F36]** [Misure di picco delle armi da fuoco](https://pmc.ncbi.nlm.nih.gov/articles/PMC5634813)
- **[F37]** [Formula di Whitham per il picco](https://stacks.cdc.gov/view/cdc/217132/cdc_217132_DS1.pdf); DuMond e altri, [1946](https://authors.library.caltech.edu/46470)
- **[F38]** [The Sun, Christchurch, 11/12/1916](https://paperspast.natlib.govt.nz/newspapers/SUNCH19161211.2.43)
- **[F39]** FAA, circolare AC 20-133, letta solo in un estratto

## Dalla 2.1: riprese vere per gli spari

Di chi gioca è il giudizio che gli spari calcolati erano troppo semplici e artificiali. La propagazione resta quella di prima: ritardo, aria, schiocco della palla, orecchio che si abitua. Cambia la sorgente.

- **Da dove**: Free Firearm Sound Library, Still North Media, CC0 1.0, `archive.org/details/FreeFirearmSoundLibrary`. `tools/suoni.py` ne taglia 64 riprese e le porta a 48 kHz mono.
- **Che armi sono**: Mosin-Nagant, Arisaka, M1917, Marlin 336, SKS, Tikka. Nessuna è un'arma di bordo del 1917-18. L'accostamento è a orecchio e per calibro **[S]**; la cadenza è quella vera di ogni arma.
- **Cannoni e scoppi**: la fisica dà il fronte dell'onda, un fucile da caccia rallentato 3,4 volte dà la grana **[S]**.
- **Vicino e largo**: a bordo e in quota la ripresa asciutta, a terra quella con l'eco. Le riprese sono compresse, perciò l'eco è riportata sotto il 22 % del colpo **[S]**.
- **Colpi presi**: nessuno ha registrato una palla che buca un biplano. Tela, legno e metallo restano calcolati, con molti più modi e schegge di prima; nel nostro aereo si aggiunge la botta nella struttura.
- **Colpi a segno**: un battito sordo entro seicento metri, solo per chi ha sparato. È un aiuto, non la realtà: il motore lo copriva. Ha un volume suo.
- **Se la cartella manca** il gioco calcola tutto come prima.

## Dalla 2.4: riprese vere anche per colpi, rotture e schianti

Chi gioca li trovava finti e sintetici. Quello che si è scritto sopra sui colpi presi vale fino alla 2.3.

- **Da dove**: quindici riprese di [BigSoundBank](https://bigsoundbank.com), Joseph Sardin, CC0 1.0. I numeri sono in `data/suoni/LICENZA.txt`. Il sito chiede che i file non li scarichi un programma: vanno presi a mano e messi in `tools/deps/colpi`.
- **Che cosa sono**: stoffa strappata, asce nel legno, rami spezzati, un albero che cade, chiodi battuti, latta, lamiere, una pala di ferro, una sedia che cade, un tuffo. **Nessuna è una palla in un biplano**: non ne abbiamo trovate di libere. `tools/suoni.py` ne ricava 101 campioni, mescolandone due o più quasi sempre **[S]**.
- **Colpi**: tela, legno e metallo non hanno più niente di calcolato. La nota si sposta ancora con la misura del pezzo.
- **Pezzi che se ne vanno**: suonano i tre più pesanti, uno dietro l'altro. Il legno si schianta, un'ala o un timone si strappano, carrello e cofano suonano di ferro.
- **Atterraggi di fortuna**: la botta è un telaio di legno che cade; più è forte, più ci si aggiungono legno, lamiera e tela. Finché il relitto striscia perde pezzi, tanto più fitti quanto più lavoro fa la terra **[S]**. Vale per tutti gli aerei.
- **Acqua**: zampilli per le pallottole; per le bombe la colonna che si alza e ricade, dopo lo scoppio.
- **Restano calcolati**: la nota di un cavo che si spezza, il vetro, il fuoco, il fruscio continuo del relitto sulla terra, una parte bassa dell'urto.
- **Corretto**: le macchie di sangue sulla carlinga suonavano come un serbatoio bucato.
