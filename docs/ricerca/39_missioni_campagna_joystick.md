# 39. Editor di missioni, campagna, joystick

Scritto il 27/12/2026. Come il 38, non è una ricerca storica: spiega le scelte. I segni sono quelli di sempre: [F] fonte, [S] stima.

## 1. L'editor di missioni

`app/editor.*`, `nucleo/scenario.*`, guida per chi scrive in [data/missioni/GUIDA.md](../../data/missioni/GUIDA.md). Si apre con F7 dalla scrivania.

- Quello che si vede sulla carta è già il file: un TOML solo, leggibile, che si passa a un amico. Si importa da finestra, trascinandolo o incollandone il testo.
- Un file che arriva da fuori non è fidato. Ha limiti di peso e di quantità, e un errore diventa una frase con la riga, non un blocco del gioco.
- I guasti si leggono mentre si scrive. Quelli gravi impediscono di volare, gli altri avvertono soltanto.
- F5 prova la missione in volo e riporta alla carta com'era. Una prova non conta per gli obiettivi.
- Quello che si butta va in `missioni/cestino/`; una carta lasciata senza salvare resta in `ultima_bozza.toml`.
- Una missione scritta sta fuori dalla guerra: non tocca il fronte né la carriera.

- Con le sole mitragliatrici si mettono fuori combattimento i nidi e si incendiano i palloni; per cataste, ponti, batterie e treni servono le bombe. Chi scrive una missione che chiede altro viene avvertito. Un nido tace quando nessuno dei due uomini può più servirlo: non serve ucciderli.

**Campagne scritte.** `poi_bene` e `poi_male` nominano il file che segue. Si accettano solo lettere, cifre e trattini, così un file ricevuto non può indicare altre cartelle. «Solstizio» è l'esempio: quattro file, con un bivio dopo il primo e un altro dopo il secondo. Le date e i fatti generali sono documentati (15 giugno l'attacco, la piena, la notte fra il 22 e il 23 il ripiegamento) [F]; aerei, orari, quote e cose a terra sono nostri [S].

## 2. La campagna dinamica: che cosa c'era già

Prima di aggiungere abbiamo confrontato quello che c'è con una campagna dinamica completa. C'erano già: ogni pilota del fronte con ore, stanchezza e carattere; la linea che si muove; comandi che scelgono, depositi, convogli e batterie; bollettini e classifica; gradi, medaglie, incarichi, trasferimenti, licenze, ferite, prigionia, epilogo. Mancavano tre cose.

### L'officina

`nucleo/officina.*`, pagina «Officina» della carriera.

- Il reparto ha un aereo per pilota e due di scorta [S], ognuno col suo numero. Le matricole vere non si inventano.
- Il motore si revisiona ogni 25 ore se è rotativo, ogni 50 se è in linea; il lavoro dura 2 o 4 giorni [S].
- Alla scadenza i cilindri hanno perso dal 2 al 6 % di compressione, al doppio dal 4 al 12, e le bronzine hanno un po' di gioco [S]. Si sente in salita.
- Da 3 buchi in su la macchina si ferma: 1 giorno, 2 oltre gli 8, 3 oltre i 25, 4 oltre i 60; due in più se manca un pezzo [S].
- Una macchina persa è sostituita dopo 3–8 giorni [S].
- Se la propria è ferma si vola con una di scorta, che non porta il segno personale. Se non ce n'è, non si vola. Lo stesso vale per i compagni.
- La precedenza guadagna un giorno a una macchina e lo toglie a un'altra. Una al giorno.
- Tutto sta nel file della carriera, in righe `OFFICINA` e `MACCHINA` aggiunte in coda: vale l'ultima. Una carriera cominciata prima riceve la sua officina quando si riapre.

Limite: per i voli che il fronte calcola da sé, gli altri piloti consumano le macchine ma non restano a terra se mancano. Restano a terra quelli che volerebbero con chi gioca.

### La consegna del comandante

Chi comanda un reparto dice come lavora, da domani: ordinaria, spingere (voli × 1,35), risparmiare (× 0,65), stare a terra (nessun volo, nemmeno d'allarme), addestrare (× 0,6, e i nuovi imparano) [S]. È un fatto del diario del fronte, quindi cambia davvero la guerra: meno fotografie, meno batterie colpite, meno perdite. In battaglia il gruppo richiama in servizio dopo tre giorni un reparto tenuto a terra. Ogni settimana arriva il conto dei voli, delle vittorie, delle perdite e delle macchine pronte. I dadi degli altri reparti non si spostano: senza consegna la guerra è la stessa di prima, volo per volo.

## 3. Joystick, manette, pedaliere, gamepad

`app/leve.*`, `app/banco_leve.*`, `data/leve/`. F2.

Trentacinque profili. **Nessuno è stato provato sull'apparecchio vero**: ogni file lo dice con `provato = false`.

| Che cosa | Da dove viene |
|---|---|
| numeri USB | la banca dati `usb.ids` e gli elenchi di SDL [F]; dove non li abbiamo trovati (WinWing) si riconosce dal nome |
| assi del TCA Sidestick | due fonti concordi: 1 e 2 la barra, 3 la torsione, 4 la levetta, con zero in avanti [F] |
| pulsanti del TCA Sidestick | sono 17; il 17 è finto e si accende da sé con la levetta in fondo, quindi non fa niente [F]. La levetta sotto la base scambia i dodici pulsanti di destra e di sinistra [F]: per chi l'ha spostata c'è il profilo «a specchio» |
| ordine degli assi degli altri | consuetudine di ogni marca [S]; la nota di ogni profilo dice che cosa controllare |

- **Archivio** (P): i profili propri hanno un nome, si copiano, si cominciano da zero, si rinominano, si importano, si esportano, si buttano nel cestino. Quelli del gioco non cambiano mai: salvando se ne fa una copia.
- **Guida** (G): chiede un comando alla volta e aspetta senza fretta. Serve per gli apparecchi che non conosciamo.
- La scelta resta legata all'apparecchio, in `leve/scelte.txt`.
- Un joystick che SDL saprebbe leggere anche come gamepad resta un joystick, coi suoi assi.

Fonti: [elenchi di SDL](https://github.com/libsdl-org/SDL/blob/main/src/joystick/SDL_joystick.c), [scheda del TCA Sidestick su Flight Simulator Wiki](https://flight.wiki.gg/wiki/Thrustmaster_TCA_Sidestick_Airbus_Edition), `usb.ids` di Debian.
