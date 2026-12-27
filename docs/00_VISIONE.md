# Visione · simulatore di volo sul fronte italiano, 1917–1918

*Il gioco si chiama **Ali di Rame** (deciso il 25/12/2026; prima il titolo provvisorio era KOTS, che resta nel nome della cartella e nei sorgenti). Decisione del 22/12/2026: fronte italiano, per un simulatore unico e originale.*

## 1. Che cosa facciamo

Un simulatore di combattimento aereo della Grande Guerra sul fronte italiano: Piave, Montello, Grappa, dall'autunno 1917 al novembre 1918. L'aspetto è quello dei simulatori VGA d'inizio anni Novanta, portato dove quelli non arrivarono. Sotto c'è una simulazione fisica vera.

| Vincolo | Scelta |
|---|---|
| Linguaggio | C++20 + SDL3, nessun motore di terzi |
| Tela | 960 × 540, 16:9 |
| Colori | 256, tavolozza indicizzata |
| Stile | pixel art dettagliata, disegnata dal programma e non da foto ridotte. Sola eccezione, le fotografie d'archivio dell'enciclopedia, che sono documenti e si presentano come tali |
| Passo | fisso, 1/480 s, deterministico: stesso seme, stesso volo |

Non è un rifacimento di *Knights of the Sky*: nessun file originale MicroProse entra nel gioco. Dal vecchio gioco web *Ali di Rame*, di cui prende il nome e il posto, vengono idee e fonti, non codice.

## 2. Le quattro regole

1. **Una cosa sola, non due.** Il pezzo che si vede, quello che vola, quello che si colpisce e quello che si rompe sono lo stesso pezzo. Se in un'ala c'è un buco, il disegno e la portanza lo leggono dallo stesso posto.
2. **Niente punti vita.** Un aereo cade perché ha perso portanza, comando, spinta, struttura o pilota. Mai perché un contatore è arrivato a zero.
3. **Ogni caduta ha una causa leggibile.** Il motore tiene la catena degli eventi: il tirante tranciato, il longherone che cede tre secondi dopo a 4 g, la semiala che si stacca. Il rapporto dopo il volo la racconta.
4. **Realistico, non frustrante.** Gli aiuti semplificano i comandi e l'informazione, mai la fisica. Il giocatore e l'IA volano con le stesse leggi.

Ogni numero porta la sua natura: **[F]** da fonte citata, **[C]** calcolato, **[S]** stima dichiarata da verificare.

## 3. Il velivolo come albero di pezzi

Un aereo è un albero di pezzi: 66 per l'Hanriot HD.1, 69 per l'Albatros D.III. Ognuno ha massa, posto, volume colpibile, resistenza aerodinamica propria e un giunto col pezzo che lo regge.

- **Cellula**: muso, abitacolo, fusoliera centrale e posteriore, ordinata di coda.
- **Ali**: piano centrale e, per ogni semiala, pannello interno, esterno ed estremità. In ogni pannello la posizione di longheroni e centine è geometrica.
- **Controventatura**: montanti, montanti di cabana, tiranti di volo e d'atterraggio, anteriori e posteriori, per lato.
- **Comandi**: alettoni, equilibratore, timone, con i loro cavi, uno per verso.
- **Motore**: cilindri contati uno per uno, carburatore, magneti, olio, radiatore se c'è, castello motore, mozzo e due pale.
- **Impianti**: serbatoi, tubazione, armi e nastri.
- **Carrello**: gambe, asse, due ruote, pattino di coda.
- **Pilota**: testa, collo, torace, addome, braccia, avambracci, mani, cosce, gambe, piedi.

Quando un giunto cede, il pezzo e tutto ciò che regge diventano **un altro corpo**, con massa, inerzia, portanza e resistenza proprie. La semiala staccata plana e si avvita da sola, perché le sue strisce alari continuano a lavorare. Anche il rottame può rompersi ancora.

## 4. Il danno

### 4.1 I colpi
Una pallottola è una retta che attraversa i pezzi in ordine e perde energia. In un'ala trova quasi sempre tela e aria. Rompe un longherone solo se la geometria dice che ci passa dentro. Lo stesso vale per schegge e pallette della contraerea.

Quanto entra dipende da materiale, spessore, velocità relativa, angolo e munizione: ordinaria, perforante, tracciante, incendiaria, esplosiva. Le durezze vengono da una tabella militare dell'epoca ([dossier 03](ricerca/03_danno_cabine_rapporto.md)). Una palla lenta ammacca, rimbalza o si ferma. Una palla che si è ribaltata entra di traverso.

Il danno progredisce. Il tubo dell'olio reciso non ferma il motore: la pressione cala, le bronzine battono, una biella sfonda il carter. Il cilindro ammaccato cede minuti dopo. Vento, freddo, pioggia e nubi cambiano le fiamme, i liquidi, la vista.

### 4.2 I carichi
A ogni passo si calcola che cosa passa in ogni giunto: forze dell'aria, inerzia, suolo, vibrazioni. Un'ala controventata lavora come una travatura. Tagliato il tirante, il longherone deve reggere da solo, e la stessa richiamata di prima lo spezza.

Le resistenze non sono scritte a mano: si ricavano dal fattore di carico di rottura e dalla velocità limite di quel tipo. Ogni esemplare varia di qualche punto secondo il seme, come il legno vero.

I cedimenti tipici restano tipici: torsione dell'ala inferiore monolongherone, tela strappata in picchiata, ogiva persa, motore strappato dal castello se manca una pala.

### 4.3 Il fuoco
Il serbatoio bucato perde, la benzina scorre indietro coi filetti d'aria, un tracciante o lo scarico la accendono. Il fuoco consuma prima la tela, poi il legno, poi il pilota, e si sposta verso poppa. Scivolare d'ala allontana le fiamme dall'abitacolo; togliere contatto e benzina toglie il combustibile. Nel 1917 nessuno dei due schieramenti dava il paracadute ai piloti da caccia.

### 4.4 Il pilota
Il pilota è un corpo, non una barra. Una mano ferita toglie forza alla cloche; una gamba, alla pedaliera; il sangue perso toglie vista e poi coscienza. Le ferite si descrivono con sobrietà, senza compiacimento.

### 4.5 Il suolo
Ogni pezzo può toccare terra. L'atterraggio senza una ruota, sulla pancia, senza un'ala o fra i filari non è un caso previsto: è la stessa fisica. L'esito dipende da velocità, assetto, terreno e da che cosa si schiaccia prima del pilota.

## 5. La contraerea

Una batteria stima quota, velocità e rotta con un errore, calcola anticipo e spoletta, spara, osserva gli scoppi e corregge. Lo shrapnel lancia pallette in un cono in avanti; la granata lancia schegge in ogni direzione. Ogni palletta vicina è un proiettile vero. Cambiare quota e rotta serve perché rompe la stima, non perché abbassa un tiro di dado. Riferimento: circa 5.040 colpi per aereo abbattuto nel 1918, secondo la fonte citata nel dossier 01.

Il fumo di ogni scoppio è generato: nessuno è uguale a un altro.

## 6. I mezzi di terra

Stesso schema dei pezzi. Costruiti finora, con dati e fonti in [ricerca/02](ricerca/02_mezzi_di_terra_e_uomini.md):

| Mezzo | Parti | Uomini |
|---|---|---|
| Autocarro Fiat 18 BL | 59: telaio, motore, radiatore, catene, ruote, centine, telone, sponde, carico | autiere, aiuto, 14 in cassone |
| Autocannone da 75/27 C.K. su Itala X | 53: autotelaio, piattaforma, affusto, canna, freno, mirino, volantini, riservette | 8 |
| 8 cm M 5/8 M.P. | 29: perno, affusto, canna di bronzo, freno, sacchi, cassette | 7 |

- Il mezzo si ferma per ciò che si rompe: motore, catena, acqua, benzina, autiere, una ruota persa.
- Il pezzo spara quanto lo servono: ogni uomo ha un compito, e chi resta copre chi cade.
- Fuoco, colpi e scoppi passano per le stesse regole degli aerei. Le munizioni a bordo possono saltare.

### 6.1 Gli uomini a terra

Corpo articolato di 17 snodi, lo stesso per piloti, serventi, autieri e fanti. Le ferite sono quelle del §4.4.

- Marciano, corrono, si gettano a terra, sparano, siedono, servono il pezzo, soccorrono, cadono.
- Si riparano solo dagli aerei nemici. Chi è ferito alle gambe non cammina.
- Il sangue segna la divisa nel punto colpito.

Da costruire: treno, cavalli e carri, trincee presidiate, teleferiche, palloni.

## 7. La grafica

- I modelli nascono dagli stessi pezzi della fisica.
- Tela, centine, cuciture, legno compensato, alluminio bocciardato, insegne e mimetiche sono materiali calcolati per pixel e ridotti alla tavolozza.
- I buchi sono buchi: sotto la tela si vedono centine e longheroni.
- Uomini e mezzi seguono la stessa regola: stoffa, cuoio, legno, ghisa e bronzo sono materiali, fango e sangue stanno dove sono caduti.
- Il disegno passa due volte: prima la profondità, poi il colore di ciò che si vede davvero. Più fili, stesso quadro al pixel.
- Retino ordinato solo fra gradini vicini della stessa rampa.
- Abitacolo proprio per ogni aereo, con gli strumenti che aveva. Ciò che non è documentato resta segnato come stima: vale per ogni aereo pilotabile, presente e futuro.
- Il pilota si vede dal suo posto: braccia, mani, ginocchia e piedi muovono davvero barra, manetta e pedaliera.
- Olio, acqua e sangue sporcano vetro, occhiali, guanti e strumenti.

### 7.1 Il rapporto di volo

Come nei simulatori MicroProse a cavallo del 1990, da F-19 a F-117: finito il volo, tutto torna su una carta.

- Un registratore tiene dieci campioni al secondo: posto, assetto, velocità, carico, giri, benzina, olio, acqua, ferite, colpi, distanza dal nemico.
- La carta del Piave si riempie col percorso, il nostro e il suo. Un riquadro segna ogni fatto degno di nota, con un'icona e una **cartolina** dipinta dal motore in quell'istante.
- Il replay va avanti, indietro, piano e in fretta. A fianco, l'aereo com'era in quel momento, coi pezzi che gli restavano.
- Il volo si salva e si riapre.

## 8. La flotta

| Tappa | Italia e alleati | Austria-Ungheria e Germania |
|---|---|---|
| 1 | Hanriot HD.1 (Macchi) | Albatros D.III (Oef.) serie 153 |
| 2 | SPAD VII, SAML S.2 | Hansa-Brandenburg C.I, Aviatik (Berg) D.I |
| 3 | Nieuport 11 (fatto), Sopwith Camel, Pomilio PE (fatto), R.E.8 (fatto) | Phönix D.I, Phönix D.II (fatto), Brandenburg D.I, Albatros D.V |
| 4 | Caproni Ca.3, SPAD XIII (fatto), Ansaldo SVA 5, Macchi M.5 | UFAG C.I, Phönix C.I, Lohner L, Gotha G.IV |

L'elenco delle tappe 2–4 è di lavoro: presenze, date e reparti vanno confermati in un dossier prima di costruire.

## 9. Le tappe

1. **Il cuore** (questa, 22/12/2026): volo, struttura, danno, fuoco, pilota, contraerea, suolo, due caccia, Officina, banco di volo. Poi, nello stesso giorno, i primi tre mezzi di terra e gli uomini del §6.
2. **La cabina e il duello** (23/12/2026): due abitacoli, pilota articolato, carta e terreno del Piave, avversario con la stessa fisica, rapporto di volo. Lo stesso giorno il **suono**, tutto sintetizzato dalla fisica ([dossier 04](ricerca/04_suono.md)).
3. **La sortita** (24/12/2026): campi, decollo, missioni, biposto e osservatore, bersagli a terra. Con lei la contraerea a scoppi procedurali, il banco delle leve per joystick e pad, l'enciclopedia di bordo.
4. **Armi e materiali** (24/12/2026, [dossier 07](ricerca/07_balistica_materiali.md)). Studio a fondo, con dossier, di armi, munizioni e strutture: velocità, traiettoria, resto di energia, penetrazione, rimbalzi, accensione, inceppamenti; poi revisione di quello che c'è, dal foro nella tela al longherone, ai corpi, ai mezzi, alle case. Limiti strutturali e modi di rompersi diversi per abete, frassino, compensato, acciaio, tela, filo.
5. **Il campo che ricorda** (24/12/2026, [dossier 08](ricerca/08_meteo.md)). Buche, macerie, relitti, ponti rotti, incendi e campi arati restano dove sono successi, da una sortita all'altra, finché qualcuno non li ripara. **Meteo dinamico** coerente con luogo, stagione e ora: fronti che passano, nebbia di pianura, foschia, temporali, vento in quota; cambia il volo, la mira, la contraerea e le decisioni di tutti.
6. **Il fronte vivo** (24/12/2026, [dossier 12](ricerca/12_fronte_vivo.md)). Le altre unità hanno ordini propri e li eseguono anche senza di noi: ricognizioni, scorte, crociere, colonne, batterie, palloni, passaggi del fiume. Chi vola li vede, li incrocia, ne legge l'esito. **Ogni pilota è una persona**: coraggio, prudenza, mira, vista, disciplina, esperienza, stanchezza; stessa fisica e stesse informazioni di chi gioca, mai vantaggi nascosti. **L'albo**: la classifica di tutti i piloti del teatro, alleati e nemici, con un profilo da aprire per ognuno (anagrafe, grado, reparto, aereo preferito, sortite, ore, vittorie rivendicate e confermate, perdite, stato: attivo, ferito, disperso, prigioniero, caduto). Regola: l'albo non genera numeri, legge ciò che è accaduto nella simulazione; chi manca all'appello manca anche in volo.
7. **Gli altri mestieri.** Oltre al caccia si vola da **ricognitore** (fotografia, osservazione, spionaggio: agenti e colombi portati oltre le linee), da **bombardiere** e da **mitragliere o osservatore**, al posto di chi spara e non di chi pilota. Ogni mestiere ha i suoi aerei, ricostruiti dentro e fuori come i primi quattro, con prestazioni, strumenti, armi e difetti propri. **Fatto finora** (24/12/2026, dossier [13](ricerca/13_osservatore_lastre_retrovie.md) e [14](ricerca/14_notte_informatori.md)): il posto dell'osservatore, le lastre e il traguardo per le bombe, le retrovie; il volo notturno con luna, stelle e proiettori; cinque missioni per gli informatori; il bombardamento delle retrovie di giorno e di notte, con i biposto; il **Caproni Ca.3**, primo plurimotore, con quattro uomini a bordo ([dossier 15](ricerca/15_caproni.md)); il **Brandenburg C.I notturno** delle compagnie G, con i carichi di bombe a scelta, le incendiarie, le fiamme agli scarichi, le luci d'atterraggio e la caccia notturna ([dossier 16](ricerca/16_brandenburg_notturno.md)); il caccia **Aviatik (Berg) D.I**, con difetti che hanno una data ([dossier 17](ricerca/17_aviatik_d1.md)); il biposto **UFAG C.I**, col cerchio che si strappa e i paracadute ([dossier 18](ricerca/18_ufag_c1.md)); il caccia **SPAD VII**, con le persiane e il serbatoio che si butta ([dossier 19](ricerca/19_spad7.md)); il caccia **Phönix D.I**, robusto, lento a rispondere e con le armi fuori portata ([dossier 20](ricerca/20_phonix_d1.md)). **Mancano** gli altri aerei, nell'ordine del [dossier 10](ricerca/10_aerei_equipaggi.md).
8. **Gli assi.** Piloti storici, ricostruiti da quello che è documentato (reparto, aereo, livrea, abitudini, dottrina), da affrontare in duello o da incontrare sul fronte; ognuno con la sua voce nell'enciclopedia. Ciò che è stima è marcato come tale. **Fatto** (25/12/2026, [dossier 21](ricerca/21_assi_e_duelli.md)): undici scontri veri, sfida libera, maniere di combattere documentate, segni personali. Il **Sopwith Camel** ([dossier 22](ricerca/22_sopwith_camel.md)) ne ha aperti tre; il **Phönix C.I** ([dossier 27](ricerca/27_phonix_c1.md), 26/12/2026) l'ultimo volo di Baracca.
9. **La carriera.** Gradi e promozioni secondo i regolamenti dei due eserciti, trasferimenti di reparto e di campo, calendario storico. Si comincia da gregari; col grado arriva la pattuglia, da schierare prima del decollo e da comandare in volo con un menù rapido. **L'aereo personale**: insegne, colori, taratura delle armi, caricamento dei nastri, strumenti, piccoli ritocchi; più si conta, più si può chiedere, sempre dentro ciò che allora si faceva. Libro di volo, statistiche, obiettivi con la loro icona. **Fatto** (25/12/2026, [dossier 23](ricerca/23_carriera_obiettivi.md)): sei carriere, gradi, medaglie, incarichi, trasferimenti, posta, libretto, pattuglia con sei formazioni e sei segnali, segno personale, 85 obiettivi. Resta: taratura delle armi, nastri, strumenti.
    - **Chiesto il 25/12/2026, viene subito dopo**: armi rifatte dalle fattezze vere, con vampa, fumo, bossoli e traccianti secondo la luce (**fatto** il 26/12/2026, [dossier 24](ricerca/24_armi_e_spari.md)); effetti a terra di scoppi e schegge, con incendi che si propagano e depositi e mezzi che possono esplodere (**fatto** il 26/12/2026, [dossier 25](ricerca/25_effetti_a_terra.md)); scelta di carico, benzina e peso, con effetto su prestazioni e fisica (**fatto** il 26/12/2026, [dossier 26](ricerca/26_carico_e_peso.md)).
10. **Le mani di chi gioca.** Lo sguardo col mouse, da ogni posto, è **fatto** (26/12/2026), e con lui i razzi Le Prieur dello SPAD VII e il moschetto dell'osservatore ([dossier 30](ricerca/30_armi_personali_e_razzi.md)). Il 27/12/2026 sono arrivati il Phönix D.II ([31](ricerca/31_phonix_d2.md)), ambulanze e ospedali ([32](ricerca/32_sanita.md)), il Nieuport 11 e i tre palloni di Ancillotto ([33](ricerca/33_nieuport11.md)). Editor di missioni e scenari (salva, esporta, importa) e cartella mod aperta. I formati sono gli stessi TOML del gioco, e nascono con le tappe che li usano: qui ricevono lo schermo per scriverli.
11. **La terra che vive da sola** (cominciata il 27/12/2026, [dossier 34](ricerca/34_guerra_a_terra.md)). Il teatro va avanti senza di noi, e ogni azione può cambiarlo. **Fatto**: artiglieria con scorte e bersagli veri, colonne e treni, conseguenze di bombe, lastre e tiri diretti; comandi che decidono da ciò che sanno ([dossier 35](ricerca/35_comandi.md)); linea che si muove in giugno e in ottobre ([dossier 36](ricerca/36_linea_mobile.md)). classifica unica di tutti i piloti e bollettini delle due parti ([dossier 37](ricerca/37_classifica_e_bollettino.md)). Le cinque tappe del piano sono compiute.
12. **Il gioco nelle mani di chi gioca** (27/12/2026, [dossier 38](ricerca/38_impostazioni_e_mod.md)). **Fatto**: impostazioni da ogni pagina, schermo in tre modi, un volume per famiglia di suoni, tastiera riassegnabile, velocità di gioco, pausa, mod con guida. E poi l'editor di missioni con le campagne scritte, l'officina, la consegna del comandante e l'archivio dei profili di joystick ([dossier 39](ricerca/39_missioni_campagna_joystick.md)).

L'ordine segue le dipendenze: il fronte vivo ha bisogno di un campo che ricorda, gli assi hanno bisogno di piloti con un carattere, la carriera ha bisogno di tutti e due e di più mestieri fra cui scegliere, e l'editor deve poter scrivere tutto questo. Resta aperto, senza tappa, il **rilievo del terreno**: oggi colli e monti si vedono ma per la fisica la pianura è piatta.
