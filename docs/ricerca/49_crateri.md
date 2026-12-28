# Buche di granata e di bomba, muri bucati, alberi abbattuti

28 dicembre 2026, per la versione 2.2. Come sono fatte le buche nel gioco, da dove vengono le misure, che cosa fanno a chi ci passa.

Segni: **[F]** fonte, **[C]** calcolato, **[S]** stima o scelta nostra, **[M]** misurato nel gioco.

## 1. Le misure

- Le *Notes on German Shells* del 1918 danno, per l'argilla: 13 cm senza ritardo, 3,5 piedi di profondità per 6,5 di larghezza (1,07 × 2,0 m); 15 cm con ritardo, 6 piedi per 13 (1,83 × 4,0 m). In terra comune le buche sono un po' più grandi, nel gesso più piccole **[F, riportato in una discussione del Great War Forum; il manuale non l'abbiamo letto]**.
- Le grandi bombarde aprivano buche di circa 7,6 m per 3,6 **[F, riportato]**.
- Le misure crescono con la radice cubica della carica. Il rapporto fra larghezza e profondità va da 6–8 a 1, per uno scoppio in superficie, a 4 a 1 per uno interrato **[F]**. Il manuale del 1918 dà buche più ripide, circa 2 a 1: sono fresche e in argilla. Per quelle fresche seguiamo il manuale **[S]**.
- Le buche della Grande Guerra sull'Altopiano (Vezzena, Luserna, Lavarone) si contano ancora oggi col rilievo laser dall'aereo **[F]**.

Raggio nel gioco: 0,85 m per la radice cubica dei chili di esplosivo, se scoppia al suolo **[S, tarato sul manuale]**. Una prova automatica controlla che un 15 cm con ritardo nell'argilla dia in media 4,0 × 1,83 m, entro il 15 %.

## 2. La forma

Ogni buca nasce da un seme preso dal punto in cui è: la stessa è uguale dalla cabina, nel replay e il giorno dopo.

| Terreno | Larghezza | Profondità sul raggio | Orlo sul raggio |
|---|---|---|---|
| terra | 1,00 | 0,98 | 0,22 |
| prato | 0,97 | 0,92 | 0,21 |
| ghiaia | 1,05 | 0,56 | 0,17 |
| roccia | 0,62 | 0,55 | 0,10 |
| bosco | 0,92 | 0,88 | 0,20 |
| strada | 0,90 | 0,80 | 0,18 |

Sono tutti **[S]**. Il seme sposta ogni misura di qualche decimo; il contorno non è mai un cerchio.

- **Spoletta**: pronta, con ritardo (orlo più alto) o schianto di un aereo (solco basso).
- **Angolo di caduta**: di striscio la buca si allunga fino al 42 % e la terra va ai lati e in avanti **[S]**.
- **Acqua**: in riva al Piave la falda è vicina e il fondo si allaga; altrove ristagna la pioggia dei giorni prima **[S]**.
- **Sovrapposizione**: chi arriva dopo scava in quello che trova.
- **Età**: l'orlo cala e il fondo si riempie.

Lungo la linea ci sono le buche di mesi di guerra: una griglia di 11 m, più fitta vicino alla riva, lontana da strade, ferrovie, campi e paesi **[S]**. Non sono scritte in nessun file. Una sola formula vale per l'occhio, per le ruote e per gli alberi, che dentro una buca non crescono.

## 3. Da dove cadono

- Il tiro di batteria si sparge secondo il pezzo e la direzione; le bombe di un aereo cadono in fila lungo la rotta.
- Il tiro di controbatteria e le bombe del fronte calcolato lasciano lo stesso disegno: fino a 30 colpi a rosa, fino a 18 bombe in striscia **[S]**.

## 4. Che cosa cambia a terra

- **Ruote**: conca e orlo sono terreno vero. Una ruota dentro ferma o ribalta.
- **Campo di volo**: se la striscia d'atterraggio si riempie di buche, gli avieri spostano la T di teli dove il prato è sano. Il giorno dopo restano solo le toppe.
- **Atterraggio di fortuna**: i piloti automatici scartano i campi bucati.
- **Colonne**: girano attorno alla buca, piano, uno per volta. Gli autocarri fuori strada, col fango, arrancano di più.
- **Treni**: davanti a un binario saltato il macchinista frena. I ferrovieri del genio lo riparano in un giorno o poco più **[S]**.
- **Fanteria**: chi si trova in una buca vecchia rischia il 30 % di schegge di chi è in piedi allo scoperto **[S]**.
- **Case**: prima di crollare si bucano, coi mattoni rotti a uno a uno, i travicelli del tetto a nudo e le schegge nell'intonaco. Le brecce restano da un volo all'altro.
- **Alberi**: resta il troncone; la chioma cade dalla parte opposta allo scoppio, e il giorno dopo non c'è più: è diventata legna **[S]**.

Che cosa non c'è: un uomo in marcia non corre a cercare la buca più vicina, ci si ripara solo se ci si trova. È lavoro della 2.4.

## 5. Quanto costa

Tempo per disegnare il paesaggio sopra la linea, senza e con le buche **[M]**:

| Quota | Senza | Con |
|---|---|---|
| 3 m | 18 ms | 26 ms |
| 12 m | 15 ms | 30 ms |
| 60 m | 8 ms | 19 ms |
| 200 m | 6 ms | 7,6 ms |

## 6. Fonti

- [Great War Forum, discussione sul raggio d'azione delle granate](https://www.greatwarforum.org/topic/283660-52-inch-shell-killing-range/), che riporta le *Notes on German Shells*, 1918. [Il manuale](https://bulletpicker.com/pdf/Notes-on-German-Shells-1918.pdf): non letto.
- Leggi di scala e proporzioni: [OSTI 6538779](https://www.osti.gov/servlets/purl/6538779), [NASA 19710024854](https://ntrs.nasa.gov/api/citations/19710024854/downloads/19710024854.pdf), [DTIC AD0891964](https://apps.dtic.mil/sti/pdfs/AD0891964.pdf).
- [Magnini e altri, 2017](https://research.unipd.it/handle/11577/3219764): i crateri degli Altipiani dal rilievo laser.

Codice: `nucleo/crateri.*`, `nucleo/segni.*`, `grafica/src/paesaggio.cpp` (`dipingi_cratere`), `grafica/src/campagna.cpp` (`breccia`). Prove: `engine/test/prove_crateri.cpp`.
