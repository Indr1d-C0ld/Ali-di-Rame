# 37 · La classifica unica e il bollettino di guerra

27 dicembre 2026. Quinta e ultima tappa della guerra a terra ([34](34_guerra_a_terra.md), [35](35_comandi.md), [36](36_linea_mobile.md)).
Segni: [F] fonte, [C] calcolo, [S] stima nostra, [M] misurato nel gioco.

## 1. Com'erano i bollettini

### Italiani [F]

Letti dodici giorni del *Diario della guerra* (26 e 27 dicembre 1917; 17 gennaio, 18 marzo, 16, 20 e 24 giugno, 15 e 16 luglio, 18 agosto, 25 e 30 ottobre 1918).

- Uno al giorno, da 80 a 250 parole, firmato Diaz. Il n. 887 è del 28 ottobre 1917, firmato Cadorna; il n. 1268 è del 4 novembre 1918, alle 12.
- Ordine fisso: la terra, settore per settore; i prigionieri e le armi prese; l'aria per ultima.
- Un giorno quieto comincia dall'artiglieria, con formule sempre simili.
- Gli aerei nemici abbattuti si contano in tutto, senza dividerli fra italiani e britannici. **Nessun pilota è nominato**, nemmeno nei giorni grandi. Qualche volta si dice dove sono caduti, o che uno è delle batterie.
- Le perdite proprie non ci sono. Quando non manca nessuno, lo si scrive.
- Il terreno perduto si ammette in generale (16 giugno), senza l'elenco dei paesi.
- Se non si è volato, si dice che è stato il tempo (25 ottobre).

### Austro-ungarici [F]

Letti quattro giorni del 1918 (29 maggio, 24 giugno, 2 agosto, 30 ottobre) su stahlgewitter.com, che li prende dalle *Amtliche Kriegs-Depeschen*; e una pagina della *Gazzetta del Veneto* del 30 luglio 1918, stampata a Udine occupata, dove quello di Vienna sta in cima alla prima colonna.

- Da Vienna, con la formula d'ufficio, firmato dal capo dello Stato Maggiore. Tre o quattro righe nei giorni quieti.
- **Il pilota è nominato, col grado e il numero della vittoria**: il 29 maggio Arigi, per la venticinquesima e la ventiseiesima.
- Il 24 giugno la ritirata dal Montello è spiegata con la piena e il maltempo, e presentata come ordinata da giorni e sfuggita al nemico.
- Il 30 ottobre lo sgombero del territorio occupato è spiegato con la volontà di arrivare all'armistizio.

### Che cosa non abbiamo trovato

Da quale vittoria in poi Vienna facesse il nome: nel gioco è la decima [S]. Il numero progressivo dei bollettini italiani giorno per giorno: una pagina dà 984 al 27 dicembre 1917, che non sta fra gli altri due; perciò nel gioco non si scrive.

## 2. Come si riconosceva una vittoria [F]

- **Italia**: dal giugno 1918 almeno due conferme da artiglieria, palloni o osservatori della prima linea. Una vittoria in più d'uno valeva intera per ciascuno. La lista del 1919 usò criteri che non si conoscono.
- **Austria-Ungheria**: intera a tutti quelli che avevano contribuito; per sei od otto mesi, nel 1918, una sola per combattimento. Valevano anche gli aerei costretti a terra.
- **Gran Bretagna**: distrutti, fuori controllo, catturati, palloni.

Nel gioco resta quello che c'era: dichiarare e vedersi riconoscere sono due cose, con probabilità diverse per parte (`Fronte::vittoria`).

## 3. La classifica (`nucleo/classifica`)

- Un elenco solo: italiani, britannici e austro-ungarici, piloti e osservatori. Otto conti: vittorie, palloni, ore, voli, scontri, lastre, tiri diretti, bombe.
- Non ha numeri suoi: li prende dall'albo a quell'ora. Chi è in aria adesso ha la spia accesa.
- A pari numero, pari posto; davanti è scritto chi ci è arrivato prima.
- Ognuno porta con sé i conti delle ultime otto albe e il giorno di ogni vittoria. Da lì vengono il posto di sette giorni fa, le frecce, il grafico della corsa e il passo delle ultime quattro settimane.
- Chi cade, è preso o parte resta dov'era. Gli altri lo passano.
- «Chi ha passato chi» è cronaca: chi resta solo in testa, chi raggiunge il primo, chi diventa primo dei suoi, chi entra fra i dieci. Di chi gioca si scrive ogni sorpasso.

## 4. Il bollettino (`nucleo/bollettino`)

All'alba i due comandi raccontano il giorno prima. Le frasi sono nostre, non dei documenti; i fatti sono quelli successi nel gioco.

| Che cosa | Comando Supremo | Vienna |
|---|---|---|
| Paesi presi | per nome | per nome |
| Paesi perduti | «in più punti» | taciuti |
| Ritirata | riportati su posizioni più adatte | la piena, gli ordini; dal 29 ottobre l'armistizio |
| Aerei nemici | quanti se ne sono **dichiarati** | quanti se ne sono dichiarati |
| Chi li ha abbattuti | mai | dalla decima vittoria, col numero |
| Aerei propri perduti | taciuti; se non manca nessuno si scrive | lo stesso |
| Depositi e passerelle propri | taciuti | taciuti |

Accanto, nell'albo, il foglio «Detto e fatto» mette i conti veri: quanti ne dice uno, quanti ne mancano all'altro.
Un bollettino uscito non cambia più, a meno che si voli in un giorno passato.

## 5. In carriera

Una lettera la prima volta che Vienna vi nomina, e poi ogni cinque vittorie; una alla settimana se il vostro posto è cambiato. Tre obiettivi: fra i primi dieci, soli in testa, una vostra vittoria nel bollettino.

## 6. Misure [M]

| Che cosa | Valore |
|---|---|
| Un anno, semi 1918, 7 e 42: dichiarati dagli alleati / perduti dagli austro-ungarici | 694 / 365, 680 / 348, 682 / 347 |
| Dichiarati dagli austro-ungarici / perduti dagli alleati | 373 / 229, 334 / 212, 349 / 206 |
| Giorni in cui Vienna nomina qualcuno | 19, 34, 46 |
| Sorpassi scritti in cronaca senza chi gioca | 11, 12, 8 |
| Nomi in classifica (vittorie), 24 giugno | 259 |
| Un quadro del foglio Classifica / Bollettini | circa 1 ms |

## 7. Che cosa manca, detto chiaro

- I bollettini veri parlano anche di pattuglie, colpi di mano e prigionieri. Nel gioco la fanteria non fa niente di tutto questo, e il bollettino non lo inventa.
- Non c'è un comunicato britannico a parte, che nella realtà usciva.
- Il testo di Vienna è in italiano, come lo leggeva chi stava a Udine.
- Una vittoria in più d'uno vale ancora per uno solo.

## 8. Come si controlla

`prove -tc="classifica*"` e `prove -tc="bollettini*"`: sette prove. Il posto di sette giorni fa è confrontato con una classifica calcolata sette giorni prima; chi è caduto non sale; i numeri del testo sono quelli del registro; un bollettino uscito resta uguale. Banco: `boll`.

## 9. Fonti

- *Il diario della guerra*, bollettini giorno per giorno: 14-18.ildiariodellaguerra.it
- *Bollettino di guerra n. 887* e *Bollettino della Vittoria*: it.wikipedia.org
- Heeresbericht austro-ungarico, 29 maggio, 24 giugno, 2 agosto, 30 ottobre 1918: stahlgewitter.com
- *La Gazzetta del Veneto*, 30 luglio 1918: manoscrittisbhu.comune.udine.it
- *Aerial victory standards of World War I*: en.wikipedia.org
