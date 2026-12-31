# Ali di Rame

Simulatore di volo della Grande Guerra sul **fronte italiano**, 1917–1918. C++20 + SDL3, 960 × 540, 256 colori, pixel art calcolata punto per punto. Sotto, ogni aereo e ogni mezzo di terra è un albero di pezzi che pesano, portano, si colpiscono, bruciano e si staccano.

[Scarica](https://github.com/Indr1d-C0ld/Ali-di-Rame/releases/latest) · [Trailer](https://timrouter.dns.army/scenario12/ali-di-rame/#trailer) · [Manuale in PDF](docs/manuale/Ali%20di%20Rame%20-%20Manuale%20%28italiano%29.pdf) · [Quick guide in English](docs/manuale/Ali%20di%20Rame%20-%20Quick%20guide%20%28English%29.pdf) · [Missioni](data/missioni/GUIDA.md) · [Mod](data/MOD.md) · [Che cosa manca](#che-cosa-manca)

[![Il trailer di Ali di Rame: uno SPAD XIII dietro un Phönix in fiamme](docs/immagini/trailer.png)](https://timrouter.dns.army/scenario12/ali-di-rame/#trailer)

**[Il trailer](https://timrouter.dns.army/scenario12/ali-di-rame/#trailer)**, due minuti e quattordici secondi, girato col motore del gioco. La regia è nostra, compresi luce, posizioni e alcuni incendi. La musica è originale, suonata col soundfont FluidR3 (licenza MIT); gli spari sono quelli della versione 2.1.0. Le buche di granata sono quelle della 2.2.0.

![Hanriot HD.1](docs/immagini/hanriot_hd1.png)
![Albatros D.III (Oef.) 153](docs/immagini/albatros_d3.png)

## Scaricare e installare

Versione **2.15.0**. I file stanno fra le [release](https://github.com/Indr1d-C0ld/Ali-di-Rame/releases/latest), con le loro impronte in `SHA256SUMS.txt`.

| Sistema | File | Che cosa fare |
|---|---|---|
| Windows 10 (1903 o dopo) e 11, 64 bit | `ali-di-rame-2.15.0-windows-x86_64.zip` | estrarre tutto, aprire `ali-di-rame.exe` |
| Debian 13 e derivate, amd64 | `ali-di-rame_2.15.0_amd64.deb` | installarlo con `apt`, come qui sotto; poi è nel menu, fra i giochi |
| Altri Linux, x86-64, glibc 2.38 o più recente | `ali-di-rame-2.15.0-linux-x86_64.tar.gz` | estrarre tutto, avviare `./ali-di-rame` |

```bash
sudo apt install ./ali-di-rame_2.15.0_amd64.deb
```

- Bastano tastiera e mouse; joystick e gamepad si configurano con F2. La rete non serve mai.
- Serve un processore x86-64 dal 2009 in poi.
- Il programma per Windows non ha una firma digitale: SmartScreen può avvisare la prima volta. È compilato da Linux. Le prove automatiche passano con Wine e su Windows Server 2025; giocato, con finestra e suono, per ora l'abbiamo provato solo con Wine.
- Per il primo volo c'è il primo capitolo del [manuale](docs/manuale/Ali%20di%20Rame%20-%20Manuale%20%28italiano%29.pdf): si parte dalla pagina del titolo, e in cinque minuti si è in aria.

## In English

[Watch the trailer](https://timrouter.dns.army/scenario12/ali-di-rame/en.html#trailer) (captions in Italian).

**Ali di Rame** ("Copper Wings") is a free, open-source flight simulator of the Italian front, 1917–1918, written in C++20 and SDL3: 960 × 540, 256 colours, every pixel computed by the program. Thirty aircraft are built from parts that carry weight, produce lift, get hit, burn and break off. Around them runs a war with 86 squadrons, over real mountains, with artillery, supply columns and a moving front line. A title page, a ten-lesson flight school and four difficulty levels ease you in. There's a career, fourteen historical duels, a mission editor, 35 joystick profiles, an encyclopedia and mod support. The game itself is in Italian only for now; the [quick guide](docs/manuale/Ali%20di%20Rame%20-%20Quick%20guide%20%28English%29.pdf) covers the keys and the first flight.

## Che cosa c'è

**Si vola**
- **Trenta aerei**: i caccia Nieuport 11, Nieuport 27, Hanriot HD.1, SPAD VII, SPAD XIII, Sopwith Camel, Albatros D.III (Oef.) serie 153, Albatros D.V, Aviatik (Berg) D.I serie 138, Phönix D.I serie 128 e D.II serie 222, i biposto SAML S.2, Hansa-Brandenburg C.I serie 169, UFAG C.I serie 161, Phönix C.I serie 121, Pomilio PE, SIA 7B, SAVOIA-Pomilio SP.3, R.E.8, Bristol F.2b e DFW C.V, il ricognitore veloce Ansaldo SVA 5, il trimotore da bombardamento Caproni Ca.3, e tre bombardieri notturni: il Brandenburg delle compagnie G e i bimotori AEG G.IV, tedesco, e Gotha G.IV, comprato dagli austro-ungarici. In più il Voisin col silenziatore, che di notte porta gli informatori oltre il Piave, e tre idrovolanti: il Macchi M.5 da Venezia, il Brandenburg W.18 da Trieste e il Lohner da Parenzo.
- **Il Brandenburg notturno**: vernice scura, tagliafiamma, due fari d'atterraggio sotto l'ala (F5), fino a 240 kg di bombe. Vola solo al buio.
- **L'Albatros D.V trema prima di rompersi**: due mitragliatrici, mano pesante, e un'ala di sotto con un longherone solo. Dai 290 all'ora vibra, e oltre i 330 bastano pochi secondi. È il caccia delle tre squadriglie tedesche scese per Caporetto; si vola fino al 24 marzo 1918.
- **Il DFW C.V gratta la terra**: è il biposto tedesco, grande e docile. In mezzo alle ruote ha un freno ad artiglio, e la corsa d'atterraggio si dimezza.
- **Il SIA 7B perde le ali**: corre e sale bene, ma gli attacchi alla fusoliera sono deboli e ogni aereo ha il suo limite. Chi strappa la barra oltre i 190 all'ora può restare senza ali, tutte insieme. Vola fino al 24 giugno 1918, quando fu vietato davvero.
- **L'SP.3 non vede dietro**: motore ed elica alle spalle, l'osservatore davanti a tutti con la sua mitragliatrice. Il motore fa da scudo, ma chi arriva in coda lo trova indifeso. Nel foglio di carico si può aggiungere il secondo treppiede: l'osservatore ci porta l'arma e spara all'indietro, sopra l'ala. Va posato piano, perché il carrello si rompe facilmente.
- **L'Aviatik cambia col calendario**: fino a metà luglio 1918 una richiamata troppo forte in velocità gli strappa le centine; poi arrivano le ali rinforzate. Dal primo luglio le armi sono a portata di mano, e il pilota le libera se si inceppano.
- **L'UFAG è veloce e ha i suoi difetti**: in salita il muso si impenna da solo, la fusoliera soffre le posate dure, il cerchio di legno dell'osservatore si allenta e può strapparsi. In cambio ha i paracadute: Backspace due volte, e ci si lancia in due. Lo fanno anche gli equipaggi nemici.
- **Il Phönix C.I è il suo contrario**: lento e fermo. I montanti a V reggono lo sbalzo dell'ala alta: persa la gamba di fuori, si torna a casa in volo piano, ma non si richiama più. Dietro non ha deriva, e l'osservatore spara quasi dappertutto.
- **Lo SPAD VII non gira, picchia**: è veloce e robusto, ma plana come un sasso. Il radiatore ha le persiane, da tenere d'occhio (F6, F7); se brucia il serbatoio del ventre lo si butta (F8 due volte) e si torna con quello dell'ala. Dalla metà di aprile del 1918 ha il motore da 180 cavalli.
- **Lo SPAD XIII corre, e può tradire**: due Vickers e il più veloce di tutti, ma fra motore ed elica ci sono due ingranaggi. L'elica gira al contrario di quella del VII, e il decollo vuole l'altro piede. Se un dente si rompe si sente urlare: a mezzo gas di solito si torna a casa, a tutto gas no. Ce l'hanno in pochi, nella 91ª accanto agli SPAD VII.
- **Lo SVA 5 non duella, se ne va**: un uomo solo fa da pilota, fotografo e bombardiere, e quasi nessuno lo raggiunge. Fra le ali non ha tiranti ma quattro puntoni d'acciaio: se ne salta uno, non ce n'è un altro a fare il suo lavoro. Vola con l'87ª, da San Pelagio.
- **Il Phönix D.I non si rompe**: è stabile e lento a rispondere, e chi lo pilota deve togliere barra in anticipo. Esce intero dalle richiamate che all'Aviatik strappano le centine. Le due armi stanno sotto il cofano: una che si inceppa resta inceppata.
- **Il Phönix D.II è più svelto e più fragile**: cinquanta chili in meno, alettoni e coda nuovi. Fino a luglio 1918 il castello del motore geme quando si tira; fino a metà agosto le estremità dell'ala si ripiegano. Poi arrivano i rinforzi, e il motore da 230 cavalli.
- **Il Nieuport 11 è già vecchio**: ottanta cavalli, un'ala e mezza, una Lewis sopra la testa. Finito il tamburo, il pilota ribalta l'arma e lo cambia a mano, in volo diritto. In picchiata l'ala piccola vibra, e chi insiste la perde.
- **L'AEG G.IV vola di notte**: tre uomini, due motori, trecento chili di bombe. È il bombardiere tedesco dell'inverno fra il 1917 e il 1918. Si passa dal volante alla torretta di prua e a quella di poppa, che spara anche sotto la coda. Se un motore si ferma la rotta si tiene ancora, ma solo tenendo la velocità.
- **Il Macchi M.5 parte dall'acqua**: uno scafo di legno, il motore in alto che spinge, due armi libere dall'elica. A Sant'Andrea, nella laguna di Venezia, i marinai mettono in moto coi piedi nell'acqua; poi si corre sul gradino, si tira e ci si stacca. Si torna ammarando: troppo forte, e lo scafo si apre e imbarca acqua. In carriera ci si presenta alla 260ª o alla 261ª, coi gradi della Marina.
- **Il Brandenburg W.18 gli risponde**: è l'idrocaccia della k.u.k. Kriegsmarine, a Trieste con Banfield. In velocità perde di poco, in salita se la gioca. Le due Schwarzlose stanno fuori, ai lati di chi pilota.
- **Il Lohner cerca sommergibili**: due uomini fianco a fianco, sedici metri d'ali, cento all'ora. Parte da Parenzo con due bombe da 50 chili. Il sommergibile ha le vedette: se vi vede in tempo si immerge, e resta un'ombra. L'osservatore guida la passata, perché le bombe vanno dove sarà. Chi scoppia vicino gli fa perdere nafta; chi scoppia addosso lo costringe a galla.
- **Il Voisin degli informatori**: vecchio, lento, con quattro ruote. Si sale a scarico libero e di là dalle linee si inserisce il silenziatore: quasi nessuno sente più niente, ma il tubo diventa rosso, e a tutto gas si sfonda.
- **Il Gotha G.IV delle Flik di Aviano**: ventiquattro metri d'ali, due Hiero che spingono, tre uomini. Dalla galleria aperta nella pancia il mitragliere spara anche sotto la coda, dove gli altri non vedono. Era un aereo difettoso, e lo è anche qui: vibra, sale piano, e senza bombe la coda si fa pesante.
- **Il Bristol F.2b attacca**: ha due posti, ma si vola come un caccia. Il pilota spara con la Vickers di prua, l'osservatore gli guarda le spalle con la Lewis. È l'aereo del 139 Squadron, a Villaverla: va a caccia in sezione, fa la scorta, fotografa e porta bombe. Se lo guida il computer e qualcuno lo attacca, si volta e combatte.
- **Il Nieuport 27 sale e gira**: è l'aereo della 79ª, con la lupa nera sul fianco. Sale un po' meglio di un Hanriot, ma in piano quasi tutti lo lasciano indietro. Ha una Vickers; nel foglio di carico si può aggiungere una Lewis sopra l'ala, che pesa ventitré chili. L'ala di sotto resta il suo punto debole.
- **Il Sopwith Camel non perdona**: gira più stretto di ogni avversario, soprattutto a destra, dove però il muso cade; tirato troppo va in vite. Vola col 28 Squadron, dal 28 novembre 1917. La miscela della benzina va tolta salendo: di solito ci pensa il pilota, con F6 e F7 la tenete voi. Per una colonna o un campo si possono chiedere quattro bombe da venti libbre.
- **Il carico si sceglie**: bombe a schegge, mine, incendiarie. Ognuna ha il suo peso, il suo effetto e la sua forma; l'aereo si alleggerisce una bomba alla volta.
- **Il foglio di carico** (F6): benzina, nastri, tipo di pallottole, bombe, peso di chi pilota. Accanto si legge che cosa ne viene, calcolato con la fisica del volo: corsa, salita, tangenza, carico di rottura, minuti di benzina, e dove cade il baricentro.
- **I razzi Le Prieur** contro i palloni, dal foglio di carico: sei sullo SPAD VII, otto sul Nieuport 11, quattro sul 27. Si accendono con un contatto solo (O) e partono sgranati, ognuno coi suoi ritardi e la sua sbandata; la mira va tenuta fino all'ultimo. Se l'idrogeno prende, conviene essere già altrove: la fiammata strina la tela.
- **Il moschetto dell'osservatore**: finiti i nastri, o rotta la mitragliatrice, resta il Carcano 91 o il Mannlicher 95. Un colpo, l'otturatore, un altro colpo, il caricatore da infilare. Ci vogliono due braccia sane. Lo fanno anche gli equipaggi nemici.
- **Di notte gli scarichi fanno fiamma**, su ogni aereo, e la fiamma tradisce. Con un caccia si può aspettare il bombardiere sopra un paese, mentre i proiettori lo cercano.
- **Ci si guarda attorno col mouse**, da ogni posto. La testa resta dove la si lascia, fino a sbirciare la coda sopra la spalla; abitacolo, braccia e ali girano nella stessa prospettiva. Dietro l'arma il mouse mira, e col tasto destro tenuto giù si guarda altrove senza muoverla.
- **Un abitacolo per ogni tipo**: strumenti, comandi e disposizione di ciascun aereo. Le lancette leggono il modello.
- **Quindici compiti**, diversi secondo l'aereo: caccia al ricognitore, scorta, pallone, colonna, campo nemico, fotografie, direzione del tiro, ponte, bombardamento delle retrovie di giorno e di notte, caccia al sommergibile. Poi quelli per il servizio informazioni: posare un uomo di là di notte, lanciarlo col paracadute, leggere le sue lenzuola, portargli piccioni, spargere manifestini. Si parte dal campo e ci si torna.
- **Il biposto ha due persone**, e ci si può sedere al posto dell'una o dell'altra (T). Dietro si gira l'anello, si spara con la Revelli o la Schwarzlose, si cambia caricatore o nastro. Dal foro nel pavimento (C) si lavora con la macchina fotografica e col traguardo per le bombe. Chi non siete voi continua a fare il suo mestiere.
- **Il Caproni ha tre motori e quattro uomini**: si governano le manette insieme o una alla volta (Y), si passa dal volante alla mitragliatrice di prua e a quella di poppa. Con un motore fermo si torna a casa, più bassi; se il pilota è ferito il volante lo prende il secondo.
- **Fotografare è un lavoro**: ventiquattro lastre 13 × 18, diaframma, tempo fra uno scatto e l'altro, rotta dritta e livellata. Il foro è una finestra sul terreno vero, e la nube che copre la lastra è la stessa che si vede in cielo.
- **Nubi una diversa dall'altra**: stracci, cumuli piatti, tondi, torri, banchi e cirri, secondo il tempo di quel giorno; nascono, crescono e si sciolgono. Chi ha esperienza le usa: arriva dal sole o da dietro una nube, e ci si rifugia quando è inseguito.
- **Ogni colpo secondo dove cade**: zampilli e cerchi sull'acqua, colonne bianche nel fiume, melma scura nel fango, polvere solo sull'asciutto. L'acqua e il fango si tengono parte delle schegge.
- **Le armi viste da chi spara**: Vickers, Schwarzlose e Fiat-Revelli sono modelli in tre dimensioni, coi coperchi, le viti e la manovella che batte. Le cartucce nel nastro sono quelle che partiranno, con la punta rossa per le traccianti.
- **Gli spari**: la palla ordinaria non si vede. La tracciante di giorno è un punto con un filo di fumo, di notte una striscia di fuoco finché brucia. La vampa di notte rischiara l'abitacolo e abbaglia; bossoli e maglie cadono dal fianco.
- **Il pilota visto dal suo posto**: braccia, mani, ginocchia e piedi muovono barra, manetta e pedali.

**Il danno**
- **Un pezzo solo per tutto**: lo stesso pezzo pesa, porta, resiste, si colpisce, si rompe e si disegna. Se un giunto cede, ciò che regge diventa un rottame che vola con la stessa fisica.
- **Balistica**: velocità, caduta, energia che resta, penetrazione, rimbalzi, inceppamenti. Contano materiale, spessore, angolo e tipo di munizione.
- **Liquidi e fuoco**: olio, acqua e benzina hanno livello e pressione. Il fuoco nasce, cresce e passa ai pezzi vicini.
- **Il serbatoio nel fuoco**: la benzina tiene fredda la lamiera, quindi quello pieno resiste e quello mezzo vuoto cede. Se era chiuso scoppia, in volo o mentre l'aereo cade; se era già crivellato si apre e versa benzina accesa. Acceso il fuoco al serbatoio, circa una caduta su quattro finisce con uno scoppio.
- **Lo schianto**: il motore si pianta, la terra si ara, le ruote corrono via. L'incendio può arrivare subito, dopo qualche secondo o mai, e togliere il contatto prima dell'urto aiuta. Fra illesi e morti c'è una fascia larga di feriti.
- **Il corpo del pilota**: testa, collo, torace, addome, braccia, mani, gambe, piedi. Un braccio ferito tira meno la barra.
- **Atterraggi di fortuna**: senza ruota, senza carrello, con un'ala mozza, su prato, vigneto o trincee. A motore fermo anche i piloti automatici scelgono un campo a portata e ci planano.

**La guerra intorno**
- **I monti sono veri**: Montello, Grappa, Altopiano e Valsugana hanno le altezze misurate dal radar della NASA, un punto ogni cento metri. Ci si passa dietro per non farsi vedere, ci si schianta contro, ci si atterra in mezzo. Gli altri piloti lo sanno, e girano fra le pareti.
- **Il golfo di Trieste ha le sue alture**: il Carso alle spalle della città e i colli dell'Istria, dalle misure radar della NASA come il resto dei monti.
- **L'Altopiano è aperto**: ci volano sei reparti alleati e tre austro-ungarici, anche in carriera.
- **Ci sono i tedeschi**: sedici reparti, dal novembre 1917 al marzo 1918, coi piloti che le fonti nominano e le insegne che descrivono.
- **Il fronte va avanti da solo**: 86 reparti hanno ordini propri ogni giorno, dal 10 novembre 1917 al 4 novembre 1918; in un anno ci passano circa 1.900 persone. Chi passa vicino a voi lo incontrate, con chi era davvero a bordo.
- **L'albo** (F4): tutti i piloti, alleati e nemici, con vittorie, voli, ore, ferite, carattere e foglio matricolare. I numeri si contano da quello che succede.
- **Una classifica sola**: italiani, britannici e austro-ungarici in fila per vittorie, palloni, ore, voli, lastre, tiri diretti o bombe. Si vede chi è in aria in questo momento, chi è salito e chi è sceso in sette giorni, chi è caduto e viene passato, e fra quanto, di questo passo, uno raggiunge l'altro. Chi va in testa finisce in cronaca; in carriera ci siete anche voi.

  ![Il foglio Classifica dell'albo: tutti i piloti del fronte, le frecce della settimana e il grafico della corsa](docs/immagini/albo_classifica.png)
- **Due bollettini al giorno**: la stessa giornata scritta dal Comando Supremo e da Vienna, ognuno a modo suo, come nei documenti. Gli italiani non nominano nessuno; Vienna fa il nome dell'asso e dà la colpa alla piena. Accanto, i conti veri.

  ![Il foglio Bollettini dell'albo: il 23 giugno 1918 visto dalle due parti, e accanto i numeri del registro](docs/immagini/albo_bollettini.png)
- **La carriera** (F5, dalla scrivania): ci si presenta a un reparto vero, in un giorno vero, da gregario. Gradi, medaglie, incarichi, licenze e trasferimenti arrivano con la posta; libretto di volo e statistiche si riempiono da soli. In officina ogni aereo del reparto ha le sue ore, le sue toppe e i suoi giorni di riparazione; chi comanda decide se il reparto spinge, risparmia, resta a terra o addestra i nuovi. Sei carriere, destino clemente o com'era davvero.
- **La pattuglia**: da gregario si sta al proprio posto dietro al capo; col grado si scelgono compagni e formazione e si comanda in volo con la lavagna dei segnali (G). Un ordine vale se chi vola accanto lo vede.
- **Piloti che scelgono**: ognuno confronta le mosse che conosce, dalla virata all'Immelmann, secondo mano, esperienza, carattere, aereo e quota. Le figure sono comandi veri sulla fisica vera: chi non è capace le sbaglia. In squadra c'è chi attacca il più isolato, chi copre in alto, chi va a liberare un compagno, e un vice se il capo cade ([dossier 50](docs/ricerca/50_piloti.md)).
- **Segnali che si vedono**: ali che dondolano, braccia che indicano, stelle Very, i nastri del capo. Li fate anche voi, col vostro braccio.
- **Chi è già vinto**: c'è chi lo lascia andare, chi lo segue giù senza sparare, chi continua a colpirlo. Viene dalle memorie dei piloti, che su questo non andavano d'accordo.
- **L'ultima spiaggia**: anche nemici e compagni, feriti o con l'aereo che cede, tentano un atterraggio di fortuna. Il terreno per loro è lo stesso che per voi, e può finire male.

  ![Un compagno indica col braccio teso dove sono i nemici](docs/immagini/gesto_indica.png)
- **L'aereo personale**: emblema, colore, fascia e muso, per chi ha cinque vittorie o una pattuglia. Il segno compare anche in volo.
- **136 obiettivi**, ognuno con la sua icona in pixel art e l'avviso in gioco.
- **I duelli** (F3): quattordici scontri veri del 1917 e 1918, dai tre palloni di Ancillotto all'ultimo volo di Baracca, da rivolare dal posto di quasi tutti quelli che c'erano, da una parte e dall'altra. Ogni pagina dice che cosa viene dalle fonti e che cosa è stimato; com'era andata si legge dopo.
- **La sfida libera**: si sceglie un pilota vero, il giorno, la quota, i gregari e chi comincia in vantaggio. Lo si incontra solo quando era al fronte, con l'aereo che volava.
- **Ognuno combatte a modo suo**: Scaroni spara solo da vicino, Baracca aspetta in quota e scende, Barker viene dal sole. Baracca, Ruffo, Brumowski, Linke-Crawford e altri hanno i loro segni dipinti sull'aereo, anche nel fronte vivo.
- **Contraerea**: la batteria stima, spara, osserva e corregge. Ogni scoppio nasce da un seme, e nessuno è uguale a un altro.
- **Il campo ricorda**: buche, relitti, macerie e campi bruciati restano da una sortita all'altra, finché qualcuno li ripara.
- **Ogni buca è diversa**: carica, spoletta, terreno e angolo di caduta decidono conca, orlo e zolle; vicino al Piave il fondo si allaga. È terreno vero: una ruota dentro e ci si cappotta. Le colonne ci girano attorno, i treni si fermano, gli avieri spostano la T dove il prato è sano. Le case si bucano prima di crollare, gli alberi perdono la chioma.
- **Il tempo di ogni giorno**: dove i bollettini lo dicono è quello vero, negli altri giorni è quello tipico del mese. Nebbia, fronti, temporali, vento in quota.
- **I cannoni sparano davvero**: ogni batteria ha i suoi ordini per la giornata e spara su quello che i suoi hanno visto, con le granate che le restano. La vampa, i secondi di volo e lo scoppio appartengono allo stesso colpo. Chi è scoperto trasloca di notte.
- **Le autoblindo Lancia**: la 1Z a due torrette fino a febbraio 1918, poi la 1ZM col tricolore. Nel giugno 1918 e alla fine d'ottobre aprono e chiudono le colonne italiane. Le pallottole ordinarie non passano i sei millimetri dei fianchi; il tetto cede da vicino, in picchiata ripida, e una bomba leggera accanto di solito basta. Sparano anche agli aerei, ma non sopra di sé. Chi vola con gli italiani le vede inseguire la ritirata austro-ungarica.
- **Due ruote**: ogni giorno i portaordini corrono in motocicletta fra i comandi e la linea. Nel giugno 1918 e dal 30 ottobre passano i bersaglieri ciclisti, col piumetto e la Bianchi pieghevole, tre volte più svelti dei fanti. Nell'inseguimento ci sono anche le motomitragliatrici Frera, che sparano all'indietro. Sotto le raffiche ci si butta nei fossi, e le macchine di chi cade restano sulla strada.
- **Carri, autocarri e treni** portano le munizioni dai depositi ai pezzi, sulle strade della carta e quasi sempre col buio. Un carro colpito ferma chi gli sta dietro, e quello che portava non arriva.
- **Quello che fate resta**: una batteria bombardata tace, un deposito bruciato lascia le sue batterie senza carri per tre notti, le lastre riportate a casa danno bersagli all'artiglieria. Il giorno dopo si legge nel bollettino.
- **I comandi decidono**: ogni mattina, settore per settore e dalle due parti, si sceglie che cosa conta con quello che si sa: guardare, far tacere le batterie, tagliare le granate, liberare il cielo, aspettare un attacco. Da lì vengono voli, tiri e molti dei vostri ordini, col motivo scritto sul foglio. Un deposito che avete fotografato può diventare il bersaglio di un altro. Le carte dei comandi stanno nell'albo:

  ![Il foglio Comandi dell'albo: cinque settori, che cosa si vuole e che cosa si sa, e la carta con i bersagli cerchiati](docs/immagini/albo_comandi.png)
- **La linea si muove**: in giugno gli austro-ungarici passano il Piave, in ottobre lo passano gli alleati. Paesi, batterie, palloni, campi e ordini seguono la linea di quel giorno, e la terra presa si vede a tratteggio su ogni carta. A destino aperto la testa di ponte di giugno dura finché reggono passerelle e granate: chi le spezza la accorcia, chi fa tacere i cannoni che ha davanti la allarga. Si vola fino al 1º novembre 1918.

  ![Un ordine di volo del 31 ottobre 1918: la terra presa a tratteggio, i campi abbandonati sbarrati, una colonna in ritirata da fermare](docs/immagini/linea_ottobre.png)
- **I pezzi sono quelli veri**: 75/27 dei due modelli e 149/35 dalla nostra parte, 8, 10 e 15 cm dall'altra. Ognuno ha il suo alzo, il suo rinculo e i suoi serventi, che scendono nei ricoveri se una bomba cade vicino.
- **Cavalli e muli** tirano i carri e aspettano alla corda nei parchi. Un aereo basso li spaventa: la colonna si ferma, e qualche carro finisce nel fosso.
- **La fanteria cammina**: plotoni in marcia sulle strade, che si buttano nei fossi se passate bassi; uomini che escono dalle trincee davanti alla linea; in ottobre, file rade sui ponti appena gettati. Chi resta nel fosso arriva tardi.
- **I tredici ponti d'ottobre**: da Pederobba a Revedoli, ognuno con le sue ore. Alcuni li vedrete a metà, altri il cannone li spezza prima di sera.
- **Le retrovie**: batterie, accampamenti, depositi di munizioni, parchi di carri, treni. Alcune sono sotto le reti, altre sono finte. Un deposito colpito salta una catasta dopo l'altra, e il giorno dopo c'è ancora il buco.
- **Gli ospedali da campo**: ville, tende con la croce sul tetto, ambulanze. Tre stanno dov'erano davvero. Non sono bersagli: chi li colpisce ne risponde.
- **Il fuoco cammina**: fusti di benzina, autocarri cisterna, tende, hangar, case ed erba secca si accendono l'uno dall'altro, e il vento decide da che parte. Un tetto brucia, si buca e crolla; il giorno dopo c'è il rudere nero.
- **Corpi a strati**: scheletro, organi, vasi e muscoli per piloti, equipaggi, fanti, serventi, cavalli e muli. Conta dove passa il colpo, con quale munizione e da quanto lontano. Il sangue si perde secondo il vaso e la pressione, inzuppa il panno, fa pozza, scurisce; quello di chi è ferito in abitacolo il vento lo tira sulla fiancata. Vale per tutti, anche per chi è guidato dal gioco.
- **La sezione a raggi X** (F9): in un angolo il bersaglio in trasparenza, la strada del nostro colpo, i pezzi e gli organi toccati. Si rivede tutto nel rapporto. Quanto si vede delle ferite si sceglie nelle impostazioni, anche niente.
- **Sotto le raffiche**: il plotone si stende e spara in aria, un compagno stringe il laccio, chi cammina va indietro da solo, per gli altri arriva la barella. Poi la colonna riparte, coi vuoti nelle file. I serventi battuti dalle pallottole stanno giù, e il pezzo tace.
- **Ogni colpo a terra lascia il suo segno**: terra, acqua, pietra, legno e ferro rispondono in modo diverso, e una palla radente rimbalza.
- **La notte**: il cielo di quella data, con luna, pianeti e stelle vere, e la Nova dell'Aquila del giugno 1918. Proiettori che ascoltano prima di accendersi, fuochi sul campo per chi torna.
- **A terra**: sei mezzi (Fiat 18 BL, ambulanza Fiat 15 ter, autoblindo Lancia 1Z e 1ZM, autocannone da 75/27 C.K., pezzo da 8 cm M 5/8 M.P.), palloni, ponti, nidi di mitragliatrici, uomini dei due eserciti con corpo articolato.

**Per cominciare**
- **La pagina del titolo**: l'insegna in rame battuto e, dietro, una pattuglia vera che gira sul Piave, ogni giorno con un aereo diverso. Da qui si riprende la carriera e si va dappertutto.
- **La scuola di volo**: dieci lezioni, dal rullaggio al brevetto, con l'aereo che si vuole. La manovra è col gesso sulla lavagna; in volo un foglietto dice che cosa fare e dov'è la bandierina, e l'istruttore, se glielo si chiede, prende i comandi e fa vedere. Alla fine c'è la pagella, in trentesimi, con scritto che cosa è costato dei punti.
- **Quattro gradi di difficoltà**: allievo, pilota, guerra vera, senza sconti. Cambiano la bravura di chi sta di là, la contraerea, gli aiuti ai comandi e i segni in aria. Aria, motore, legno e pallottole sono gli stessi per tutti. Le sei voci si scelgono anche una per una.

**Sul tavolo**
- **Le lastre sul tavolo**: tornati a casa si guardano a una a una con la lente, si contano le piazzole e si monta il mosaico. Il comando sa solo quello che si legge lì sopra.
- **Rapporto di volo**: replay sulla carta del Piave, telemetrie, riquadri sui fatti notevoli e una cartolina per ciascuno.
- **Enciclopedia** (F1): 162 voci con figure girate dal motore del gioco, dati e fonti. Ci sono anche 24 immagini d'archivio, quasi tutte degli anni di guerra, stampate in seppia nella tavolozza del gioco: si ingrandiscono, si avvicinano e portano il credito sul margine.
- **Editor di missioni** (F7, dalla scrivania): sulla carta del Piave si posano voli, batterie, ponti, palloni e depositi, si scrivono scopi ed eventi, si prova in volo e si torna alla carta. Ogni missione è un file che si salva, si esporta e si importa anche trascinandolo. Più missioni si legano in una campagna, con strade diverse se si riesce o si fallisce. Quattordici vengono col gioco: quattro formano la campagna «Solstizio», sei la campagna «Vittorio Veneto». La guida è in [data/missioni/GUIDA.md](data/missioni/GUIDA.md).
- **Joystick e gamepad** (F2): 35 profili per joystick, manette, pedaliere e gamepad, fra cui il Thrustmaster TCA Sidestick Airbus Edition col suo quadrante; e poi Logitech, Saitek, VKB, VIRPIL, WinWing, Turtle Beach, CH. Se ne fanno di propri, con un nome: si copiano, si importano, si esportano, e una guida assegna i comandi uno alla volta. Ogni asse si calibra e si ritocca.
- **Impostazioni** (F10, da ogni pagina e in volo): schermo, suono, comandi, tastiera, gioco, interfaccia. Ogni voce ha la sua spiegazione e una figura che mostra che cosa cambia. Vale subito, si salva da sé e con R torna di serie.
  - L'immagine riempie la finestra, in proporzione, stirata o a multipli interi. Si regolano luminosità, contrasto e colore.
  - Sette famiglie di suoni, ognuna col suo volume. L'orecchio del pilota resta quello simulato: si regola solo ciò che esce.
  - Quarantadue comandi da tastiera, tutti riassegnabili; i testi in volo seguono i tasti scelti.
  - La velocità va dal 25 al 200 %: cambia il ritmo, non la fisica. I duelli vinti al rallentatore hanno un tempo a parte.
- **Mod**: una cartella con gli stessi file del gioco, anche solo con le righe che cambiano. Si creano, si accendono e si ordinano dal gioco, che le prova prima e dice quale riga non va. La guida è in [data/MOD.md](data/MOD.md).
- **Suono**: motori, fili, vento e fuoco calcolati dalla fisica; spari, colpi a segno, rotture e schianti da riprese vere, una voce per ogni arma, alla sua cadenza. La granata si vede prima e si sente dopo, la palla schiocca prima dello sparo. Un colpo che entra nel nostro aereo suona di tela, legno o metallo; un'ala che cede si schianta e si strappa, un atterraggio di fortuna perde listelli e lamiere finché il relitto non si ferma, un colpo nell'acqua schizza; una nostra raffica a segno è un battito sordo, con un volume suo.

| | |
|---|---|
| ![](docs/immagini/titolo.png) La pagina del titolo | ![](docs/immagini/scuola.png) La scuola: la lavagna e il registro dei voti |
| ![](docs/immagini/scuola_rullaggio.png) In lezione: il foglietto dell'istruttore, e la bandierina | ![](docs/immagini/scuola_pagella.png) La pagella |
| ![](docs/immagini/ordini.png) L'ordine di volo, col tempo del giorno e le notizie di ieri | ![](docs/immagini/rapporto_missione.png) Il rapporto della missione |
| ![](docs/immagini/bombardamento_traguardo.png) Il deposito sotto il filo: «adesso! sgancia!» | ![](docs/immagini/rapporto_bombardamento.png) Il rapporto, con la cartolina della catasta che salta |
| ![](docs/immagini/impostazioni_schermo.png) Le impostazioni: lo schermo | ![](docs/immagini/impostazioni_tastiera.png) La tastiera, tutta da riassegnare |
| ![](docs/immagini/impostazioni_mod.png) Le mod, e una scheda di serie da copiare | ![](docs/immagini/pausa.png) La pausa |
| ![](docs/immagini/albo.png) L'albo: il foglio di un asso | ![](docs/immagini/albo_cronaca.png) La cronaca di un giorno |
| ![](docs/immagini/albo_reparti.png) I reparti | ![](docs/immagini/albo_bilancio.png) Il bilancio, settimana per settimana |
| ![](docs/immagini/editor_carta.png) L'editor di missioni | ![](docs/immagini/editor_elenco.png) L'elenco, con le campagne «Solstizio» e «Vittorio Veneto» |
| ![](docs/immagini/carriera_comandante.png) Chi comanda il reparto ne decide la giornata | |
| ![](docs/immagini/joystick_profili.png) L'archivio dei profili di joystick | ![](docs/immagini/carriera_officina.png) L'officina del reparto |
| ![](docs/immagini/carriera_oggi.png) La carriera: gli ordini del giorno e il proprio foglio | ![](docs/immagini/carriera_aereo.png) L'aereo personale |
| ![](docs/immagini/carico_razzi.png) Il foglio di carico: che cosa si mette a bordo, e che cosa ne viene | ![](docs/immagini/terra_autocarri.png) Una colonna con la benzina, colpita |
| ![](docs/immagini/terra_casa.png) Un rustico: prende, si buca, crolla, resta nero | ![](docs/immagini/terra_notte.png) Un fusto che cede, di notte |
| ![](docs/immagini/carriera_obiettivi.png) Gli obiettivi | ![](docs/immagini/carriera_lavagna.png) In volo, la lavagna dei segnali alla pattuglia |
| ![](docs/immagini/armi_vampa_notte.png) Un colpo di Vickers nella notte: la vampa accende tutto l'abitacolo | ![](docs/immagini/armi_manovella.png) L'arma è inceppata: la mano è sulla manovella |
| ![](docs/immagini/gesto_cabina.png) Lo stesso segno, fatto da voi | ![](docs/immagini/figura_looping.png) Un looping, dal libro di bordo |
| ![](docs/immagini/duelli.png) Gli scontri veri | ![](docs/immagini/sfida.png) La sfida libera |
| ![](docs/immagini/duello_rapporto.png) Il rapporto: com'è andata, e come andò allora | ![](docs/immagini/insegne.png) I segni personali |
| ![](docs/immagini/saml_s2.png) SAML S.2 | ![](docs/immagini/brandenburg_c1.png) Hansa-Brandenburg C.I |
| ![](docs/immagini/cabina_saml.png) Il posto di pilotaggio del SAML | ![](docs/immagini/cabina_brandenburg.png) Quello del Brandenburg, col volante |
| ![](docs/immagini/aviatik_d1.png) Aviatik (Berg) D.I | ![](docs/immagini/cabina_aviatik.png) Il volantino, le finestrelle, le armi arretrate dell'estate 1918 |
| ![](docs/immagini/aviatik_centine.png) Una richiamata di troppo, nel giugno 1918 | ![](docs/immagini/aviatik_muso.png) Il radiatore nel muso e i cilindri scoperti |
| ![](docs/immagini/bersaglieri_ciclisti.png) I bersaglieri ciclisti, con la Bianchi pieghevole | ![](docs/immagini/motomitragliatrice.png) La motomitragliatrice, dalla fotografia del Museo Frera |
| ![](docs/immagini/macchi_m5.png) Il Macchi M.5 plana sul gradino davanti a Sant'Andrea | ![](docs/immagini/cabina_macchi_m5.png) Il suo abitacolo; il posto degli strumenti è una stima |
| ![](docs/immagini/sant_andrea.png) La base della Marina, sull'isola di Sant'Andrea | ![](docs/immagini/macchi_m5_scivolo.png) L'M.7101 della 260ª sul carrello, davanti allo scivolo |
| ![](docs/immagini/brandenburg_w18.png) Il Brandenburg W.18 A.78, coi marinai di Trieste | ![](docs/immagini/cabina_brandenburg_w18.png) Il suo abitacolo; il posto degli strumenti è una stima |
| ![](docs/immagini/lohner_l.png) Il Lohner L.127, com'è a Vigna di Valle | ![](docs/immagini/cabina_lohner_l.png) Il posto di sinistra, accanto all'osservatore |
| ![](docs/immagini/sommergibile.png) Un sommergibile italiano a galla | ![](docs/immagini/sommergibile_ombra.png) L'ombra, a undici metri |
| ![](docs/immagini/voisin.png) Il V.1309, con la navicella di metallo e le quattro ruote | ![](docs/immagini/cabina_voisin.png) L'abitacolo del Voisin; a destra, rossa, la maniglia del silenziatore |
| ![](docs/immagini/gotha.png) Lo 08.11 della Flik 101/G, primavera 1918 | ![](docs/immagini/cabina_gotha.png) L'abitacolo del Gotha, dalla fotografia di un esemplare tedesco |
| ![](docs/immagini/aeg.png) L'AEG G.IV del gruppo 4, inverno 1918 | ![](docs/immagini/cabina_aeg.png) Il suo abitacolo, da una fotografia del 1918 |
| ![](docs/immagini/bristol.png) Il Bristol F.2b D8084 del 139 Squadron, Villaverla | ![](docs/immagini/cabina_bristol.png) Il suo abitacolo, dalle fotografie dell'Imperial War Museum |
| ![](docs/immagini/nieuport27.png) Il Nieuport 27 di Marziale Cerutti, 79ª Squadriglia | ![](docs/immagini/cabina_nieuport27.png) Il suo abitacolo, ricostruito: la Vickers è a destra |
| ![](docs/immagini/nieuport27_coda.png) Il numero 19750, l'asso di bastoni e la coda a mezzo cuore | ![](docs/immagini/nieuport27_lupa.png) La lupa della 79ª, ricalcata da una fotografia |
| ![](docs/immagini/spad7.png) SPAD VII della 77ª | ![](docs/immagini/cabina_spad.png) L'abitacolo dello SPAD, con la finestra per l'arma |
| ![](docs/immagini/spad13.png) SPAD XIII della 91ª, col grifone | ![](docs/immagini/cabina_spad13.png) Il suo abitacolo: due Vickers, l'anello sulla sinistra |
| ![](docs/immagini/spad13_muso.png) L'elica più alta dell'albero, e il mozzo coi suoi bulloni | ![](docs/immagini/spad13_tavola.png) Il contagiri grande a destra, sulla sua mensola |
| ![](docs/immagini/phonix_d1.png) Phönix D.I della Flik 30/J | ![](docs/immagini/cabina_phonix.png) L'abitacolo del Phönix, con gli indicatori di benzina |
| ![](docs/immagini/phonix_coda.png) La coda a triangolo e il dorso a colpi di spugna | ![](docs/immagini/phonix_muso.png) Le canne che escono dai fianchi: in volo non si raggiungono |
| ![](docs/immagini/sopwith_camel.png) Sopwith Camel del 28 Squadron | ![](docs/immagini/cabina_camel.png) L'abitacolo del Camel: due Vickers, il cannocchiale Aldis e l'anello |
| ![](docs/immagini/camel_barker.png) Il B6313 di William Barker | ![](docs/immagini/camel_bombe.png) Quattro bombe Cooper sotto la fusoliera |
| ![](docs/immagini/camel_dal_sole.png) 21 giugno 1918: Barker scende dal sole su Motta | |
| ![](docs/immagini/spad_serbatoio.png) Il serbatoio del ventre, buttato in volo | ![](docs/immagini/spad_pancia.png) L'apertura che resta |
| ![](docs/immagini/ufag_c1.png) UFAG C.I | ![](docs/immagini/cabina_ufag.png) Il posto di pilotaggio dell'UFAG |
| ![](docs/immagini/ufag_esagoni.png) La 161.37 a esagoni, giugno 1918 | ![](docs/immagini/ufag_tubus.png) Giù col Tubus |
| ![](docs/immagini/phonix_c1.png) Phönix C.I 121.17 della Flik 28/D | ![](docs/immagini/cabina_phonix_c.png) Il suo posto di pilotaggio |
| ![](docs/immagini/phonix_c_coda.png) Il piano a cuore, il timone a virgola, nessuna deriva | ![](docs/immagini/phonix_c_osservatore.png) Dal cerchio dell'osservatore |
| ![](docs/immagini/pomilio_pe.png) Pomilio PE | ![](docs/immagini/cabina_pomilio.png) Il suo abitacolo: gli scarichi a destra, il radiatore sull'ala |
| ![](docs/immagini/sia7b.png) SIA 7B della 36ª Squadriglia | ![](docs/immagini/cabina_sia.png) Il suo abitacolo: davanti, il gradino e il cofano |
| ![](docs/immagini/sp3.png) SAVOIA-Pomilio SP.3 della 33ª Squadriglia | ![](docs/immagini/cabina_sp3.png) Il suo abitacolo: davanti a chi pilota sta l'osservatore |
| ![](docs/immagini/sva5.png) Ansaldo SVA 5 dell'87ª | ![](docs/immagini/cabina_sva5.png) Il suo abitacolo, da un cruscotto conservato |
| ![](docs/immagini/ponte_fanti.png) Ottobre 1918: la fanteria passa il Piave | ![](docs/immagini/fanteria_marcia.png) Un plotone in marcia |
| ![](docs/immagini/re8.png) R.E.8 del 34 Squadron | ![](docs/immagini/cabina_re8.png) L'abitacolo dell'R.E.8, fra i due camini di scarico |
| ![](docs/immagini/cannone_149.png) Il 149/35: niente freno, rincula sulle rampe | ![](docs/immagini/obice_10.png) L'obice austro-ungarico da 10 cm |
| ![](docs/immagini/cavalli.png) I cavalli di un parco, alla corda | ![](docs/immagini/muli.png) I muli in coda alla colonna |
| ![](docs/immagini/duello_montello.png) 19 giugno 1918: il Montello, da tre posti | ![](docs/immagini/ospedale.png) Un ospedale da campo: la villa, le tende, le ambulanze |
| ![](docs/immagini/guerra_autocarri.png) 17 giugno 1918: autocarri verso le batterie | ![](docs/immagini/guerra_controbatteria.png) 15 giugno, controbatteria: le granate cadono fra le piazzole |
| ![](docs/immagini/guerra_treno.png) Un treno di munizioni | ![](docs/immagini/guerra_carri.png) Carri austro-ungarici |
| ![](docs/immagini/nieuport11.png) Nieuport 11 della 77ª | ![](docs/immagini/cabina_nieuport.png) Il suo abitacolo, con la cappottina di lamiera |
| ![](docs/immagini/nieuport11_coda.png) La mimetica a riccioli e il cuore della squadriglia | ![](docs/immagini/ancillotto_razzi.png) 5 dicembre 1917: gli otto razzi partono verso il pallone di Rustignè |
| ![](docs/immagini/phonix_d2.png) Phönix D.II della Flik 68/J | ![](docs/immagini/cabina_phonix_d2.png) Il suo abitacolo |
| ![](docs/immagini/albatros_d5.png) Albatros D.V della Jasta 39, col corvo | ![](docs/immagini/cabina_albatros_d5.png) Il suo abitacolo: due LMG 08/15 e la barra a due mani |
| ![](docs/immagini/dfw_c5.png) DFW C.V, il biposto della 14ª armata tedesca | ![](docs/immagini/cabina_dfw.png) Il suo posto di pilotaggio, col volante |
| ![](docs/immagini/monti_kiss.png) 24 maggio 1918: fra Grigno e Lamon, la fine di Kiss | ![](docs/immagini/monti_abitacolo.png) Lo stesso scontro, dal Phönix |
| ![](docs/immagini/monti_fianco.png) La Valsugana sotto le ali | ![](docs/immagini/albatros_d5_strisce.png) Le strisce di Loeser, un altro pilota della Jasta 39 |
| ![](docs/immagini/monti_ordine.png) Un ordine per l'Altopiano, coi monti tratteggiati sulla carta | |
| ![](docs/immagini/caproni_ca3.png) Caproni Ca.3 | ![](docs/immagini/caproni_notte.png) La tinta per la notte |
| ![](docs/immagini/cabina_caproni.png) I due volanti del Caproni, e davanti l'uomo di prua | ![](docs/immagini/caproni_poppa.png) In piedi sopra il motore centrale, a poppa |
| ![](docs/immagini/brandenburg_notte.png) Il Brandenburg notturno: la vernice scura e il tagliafiamma | ![](docs/immagini/incendiarie.png) Tre incendiarie fra le tende di un campo |
| ![](docs/immagini/fiamme_scarico.png) Senza tagliafiamma lo scarico si vede da lontano | ![](docs/immagini/fari_atterraggio.png) I due fari sotto l'ala, a cinque metri dal prato |
| ![](docs/immagini/caproni_avviamento.png) Padova: si lancia l'elica centrale | ![](docs/immagini/enciclopedia_caproni.png) Il Caproni nell'enciclopedia |
| ![](docs/immagini/osservatore_arma.png) Dietro, nel SAML: la Fiat-Revelli sull'anello | ![](docs/immagini/osservatore_macchina.png) Il foro nel pavimento e la macchina Lamperti |
| ![](docs/immagini/osservatore_traguardo.png) Il traguardo per le bombe, sul Brandenburg | ![](docs/immagini/deposito_in_aria.png) Un deposito di munizioni che salta |
| ![](docs/immagini/lastra_lente.png) Una lastra sotto la lente | ![](docs/immagini/lastre_mosaico.png) Il mosaico della striscia |
| ![](docs/immagini/raggi_volo.png) La sezione a raggi X: dove è passato il nostro colpo | ![](docs/immagini/raggi_rapporto.png) La stessa, da rivedere nel rapporto |
| ![](docs/immagini/soccorso.png) Dopo una raffica: un compagno soccorre un ferito | ![](docs/immagini/nubi_specie.png) Torri, tondi, piatti: le nubi di una giornata |
| ![](docs/immagini/bomba_acqua.png) Una bomba nel Piave | ![](docs/immagini/raffica_acqua.png) Una raffica nell'acqua |
| ![](docs/immagini/crateri.png) Granate su un prato già battuto, con l'acqua sul fondo delle buche | ![](docs/immagini/casa_bucata.png) Una casa colpita, ancora in piedi |
| ![](docs/immagini/buca_strada.png) Una granata sulla strada: la colonna ci gira attorno | ![](docs/immagini/campo_bombardato.png) La T spostata accanto alla striscia bucata |
| ![](docs/immagini/piave_dall_alto.png) Il Piave, con le buche della linea | ![](docs/immagini/nebbia.png) 26 dicembre 1917: la nebbia di Santo Stefano |
| ![](docs/immagini/notte_informatore.png) L'informatore è di là, e saluta chi riparte | ![](docs/immagini/notte_cabina.png) Di notte, col lumino sul cruscotto |
| ![](docs/immagini/notte_ceste.png) Piccioni per un informatore: il filo segna dove cadrà la cesta | ![](docs/immagini/notte_proiettori.png) I proiettori |
| ![](docs/immagini/manifestini.png) Manifestini | ![](docs/immagini/rapporto_notte.png) Il rapporto di un volo notturno |
| ![](docs/immagini/enciclopedia_shrapnel.png) L'enciclopedia | ![](docs/immagini/enciclopedia_drachen.png) Il pallone austro-ungarico |
| ![](docs/immagini/enciclopedia_fotografia.png) Una fotografia d'archivio nel libro | ![](docs/immagini/fotografia_ingrandita.png) La stampa ingrandita, sul tavolo |
| ![](docs/immagini/comandi.png) La prova dei comandi | ![](docs/immagini/enciclopedia_saml.png) Una scheda d'aereo |

### I primi due caccia, il danno, la terra

![Animazione: cabina, olio, fuoco, rapporto](docs/immagini/duello.gif)

| | |
|---|---|
| ![](docs/immagini/cabina_hanriot.png) Hanriot HD.1, dal posto di pilotaggio | ![](docs/immagini/cabina_hanriot_giu.png) Lo sguardo in basso: tavola, scarichi, mani |
| ![](docs/immagini/cabina_albatros.png) Albatros D.III, col radiatore nell'ala | ![](docs/immagini/cabina_albatros_giu.png) La doppia presa ad anello e i rubinetti |
| ![](docs/immagini/sguardo_fianco.png) SPAD XIII: la testa girata a sinistra | ![](docs/immagini/sguardo_dietro.png) Sopra la spalla, verso la coda |
| ![](docs/immagini/razzi_tubi.png) I razzi Le Prieur sui montanti dello SPAD VII | ![](docs/immagini/razzi_pallone.png) La salva, e il pallone che prende fuoco |
| ![](docs/immagini/moschetto_mira.png) Finiti i nastri: il moschetto 91, dagli occhi dell'osservatore | ![](docs/immagini/moschetto_fuori.png) Lo stesso gesto da fuori, sul SAML |
| ![](docs/immagini/cabina_olio.png) Tubo dell'olio reciso | ![](docs/immagini/cabina_occhiali.png) La mano lascia la manetta e pulisce gli occhiali |
| ![](docs/immagini/duello.png) Nel mirino | ![](docs/immagini/fuoco_in_volo.png) Il fuoco al serbatoio, e il vento che lo tira verso la coda |
| ![](docs/immagini/rapporto.png) Il rapporto di volo | ![](docs/immagini/rapporto_telemetria.png) Le telemetrie |
| ![](docs/immagini/cartoline.png) Le cartoline di un volo | ![](docs/immagini/schianto.png) Dopo l'urto: i rottami bruciano dove si sono fermati |
| ![](docs/immagini/ala_persa.png) Tiranti tranciati: l'ala cede | ![](docs/immagini/incendio.png) Pochi secondi dopo, brucia tutto |
| ![](docs/immagini/scoppio.png) Il serbatoio scoppia in volo | ![](docs/immagini/scoppio_dopo.png) La palla di fuoco resta indietro, l'aereo brucia ancora |
| ![](docs/immagini/spad_butta_fuoco.png) Lo SPAD XIII butta il serbatoio in fiamme | ![](docs/immagini/schianto_urto.png) L'urto, coi serbatoi pieni |
| ![](docs/immagini/senza_carrello.png) Sulla pancia, senza carrello | ![](docs/immagini/crivellato.png) Tela strappata, benzina che cola |
| ![](docs/immagini/contraerea.png) Shrapnel e granate | ![](docs/immagini/hanriot_sotto.png) L'Hanriot visto da sotto |
| ![](docs/immagini/fiat_18bl.png) Fiat 18 BL | ![](docs/immagini/autocannone.png) Autocannone da 75/27 C.K. coi serventi |
| ![](docs/immagini/lancia_1zm.png) Una Lancia 1ZM in testa alla colonna, giugno 1918 | ![](docs/immagini/lancia_1z.png) Una 1Z con due torrette, dicembre 1917 |
| ![](docs/immagini/m5_8.png) 8 cm M 5/8 M.P. nella piazzola | ![](docs/immagini/uomini.png) Le divise dei due eserciti |
| ![](docs/immagini/marcia.png) Colonna in marcia: tallone, pianta, punta | ![](docs/immagini/corsa.png) Di corsa, col fucile in mano |
| ![](docs/immagini/granata.png) Granata accanto al camion | ![](docs/immagini/impostazioni_suono.png) Il foglio del suono: otto famiglie, coi colpi a segno a parte |

![Animazione: serventi, marcia, danni](docs/immagini/a_terra.gif)

Il suono si controlla anche con gli occhi: tempo da sinistra a destra, frequenza dal basso in alto.

![Spettrogrammi di otto registrazioni](docs/immagini/spettri.png)

## Compilare

I salvataggi (segni sul campo, diario del fronte, comandi) stanno nella cartella dei dati dell'utente, in `melchior/ali-di-rame`. Il gioco si chiamava provvisoriamente KOTS: se c'è la vecchia cartella `melchior/kots`, al primo avvio il suo contenuto viene copiato nella nuova, e la vecchia resta dov'è. Una campagna cominciata su Windows si può portare su Linux e viceversa, ma dal seme vengono giorni diversi: i due compilatori tirano i dadi in ordine diverso. Conviene finirla dov'è cominciata.

Servono un compilatore C++20, CMake 3.25, Ninja e SDL3 3.2 o più recente. Su Debian 13:

```bash
sudo apt install g++ cmake ninja-build libsdl3-dev
```

Poi, dalla cartella del repo, si compila; senza `--solo` si lanciano anche le prove:

```bash
engine/costruisci.sh --solo
```

```bash
engine/build/ali-di-rame
```

Due opzioni di CMake servono a chi modifica il codice: `-DALI_SEVERO=ON` ferma la compilazione a ogni avviso, `-DALI_CONTROLLI=ON` controlla la memoria mentre il programma gira, molto più lento. Su GitHub le [prove](.github/workflows/prove.yml) partono da sole a ogni modifica del motore, su Linux e su Windows; i [controlli di memoria](.github/workflows/controlli.yml) una volta la settimana.

I pacchetti si fanno con `tools/pacchetto.sh` (`linux`, `debian`, `windows`), le prove della versione per Windows con `tools/prove-windows.sh`, che usa Wine. Per quella versione servono [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) e il pacchetto di sviluppo mingw di SDL3, in `tools/deps/windows/llvm-mingw` e `tools/deps/windows/sdl3`, oppure altrove con `LLVM_MINGW` e `SDL3_MINGW`. Quello generico per Linux porta con sé SDL3 e sndio, presi da `tools/deps/sysroot`: due pacchetti Debian estratti lì.

## Volare

Alla partenza si apre la pagina del titolo: chi non ha mai volato trova già scelta **la scuola**. *Un ordine di volo* apre la scrivania: le frecce scelgono aereo, compito, giorno, ora, tempo e avversari; Invio parte.

Questi sono i tasti di serie. Si cambiano con F10, foglio Tastiera; fissi restano Esc, Invio, le cifre, F1, F2, F4, F10, F11, + e −.

| Tasto | Effetto |
|---|---|
| frecce, A D, W S | barra (giù tira), pedaliera, manetta |
| spazio, O | fuoco; sgancio delle bombe, o contatto ai razzi |
| I, K | contatto e poi via i tacchi; toglie il contatto |
| V | vista |
| F5 | luci d'atterraggio, sul Brandenburg notturno |
| F6, F7 | sullo SPAD: chiudono e aprono le persiane del radiatore; insistendo oltre il fondo tornano automatiche |
| F6, F7 | sul Camel: miscela più povera, più ricca; insistendo oltre il fondo torna al pilota |
| F8 | sullo SPAD, due volte: via il serbatoio principale |
| Backspace | due volte: ci si lancia col paracadute, se l'aereo lo ha (UFAG, Phönix C.I) |
| T | nel biposto: dal pilota all'osservatore e ritorno; sul Caproni pilota, prua, poppa |
| Y | sul Caproni, dal volante: una manetta alla volta (sinistra, centrale, destra), poi di nuovo tutte |
| Y, dal posto dietro | il moschetto al posto della mitragliatrice, e ritorno |
| C, dal posto dietro | dall'arma al foro nel pavimento: macchina fotografica e traguardo |
| mouse, da chi pilota | gira la testa; tasto sinistro: fuoco; tasto destro, tasto di mezzo o Inizio: di nuovo davanti |
| mouse, dal posto dietro | si punta l'arma, si guarda dal foro; tasto sinistro: fuoco; tasto destro tenuto giù: si guarda altrove |
| Q E X Z, Maiusc | la testa: sinistra, destra, dietro, in alto; gli strumenti |
| J | carta sul ginocchio |
| G, poi 1–7 | in missione: la lavagna dei segnali alla pattuglia |
| L, P | si torna a casa; pilota automatico |
| virgola e punto | tempo più lento e più svelto |
| Invio, R | rapporto, da capo |
| Esc, Pausa | la pausa, da cui si va a impostazioni, joystick, libro, albo, rapporto, ordini |
| F9 | la sezione a raggi X dei nostri colpi, accesa o spenta |
| + e −, 0 | volume, muto |
| N, H | numeri sì o no, aiuto sì o no |
| F1, F2, F4, F10, F11 | enciclopedia, joystick e gamepad, albo, impostazioni, schermo intero |
| F2, ultime tre righe | il mouse: sguardo acceso o spento, sensibilità, alto e basso rovesciati; si salva da sé |
| F3, F5, F6, F7, F8 | dalla scrivania: duelli, carriera, foglio di carico, missioni, scuola; Esc torna al titolo |

G, dalla scrivania, apre il **volo libero**, che serve a provare: 1–9 rompono un pezzo (tiranti, incendio, estremità d'ala, ruota, carrello, pala, raffreddamento, pilota, equilibratore), B sceglie l'avversario, C accende la contraerea, G mette le truppe a terra, M cambia ora e tempo, Tab cambia aereo.

### Nelle impostazioni

| Tasto | Effetto |
|---|---|
| Tab | il foglio: schermo, suono, comandi, tastiera, gioco, interfaccia, mod |
| su, giù; di lato | la voce; si cambia. Sulle mod: l'ordine |
| Invio | si cambia il tasto; la mod si accende o si spegne |
| Canc | si toglie il tasto a un comando |
| R, Maiusc R due volte | di serie la voce; di serie tutto il foglio |
| F10, Esc | si chiude |

### Nell'albo

| Tasto | Effetto |
|---|---|
| lettere | si cerca un nome, anche senza accenti |
| frecce, Pag, Inizio, Fine | si sceglie una riga; di lato si cambia colonna o giorno |
| virgola, punto | parte (italiani, britannici, austro-ungarici), stato (in forza, perduti, assi) |
| Invio | dal pilota al suo reparto, dal reparto ai suoi uomini, dalla notizia a chi c'era |
| Tab | piloti, classifica, reparti, cronaca, bollettini, comandi, bilancio |
| di lato, nella classifica | che cosa si conta; il punto lascia solo chi può ancora volare |
| F3, dalla scrivania | si sfida il pilota che si sta guardando |
| F5, dalla scrivania | destino aperto oppure storico |

### Nella carriera

| Tasto | Effetto |
|---|---|
| Tab | oggi, posta, libretto, reparto, officina, conti, obiettivi, aereo |
| frecce | su e giù una riga, di lato si cambia la voce scelta |
| Invio | si vola; dall'aereo, si dipinge |
| F6 | il foglio di carico per il volo scelto; le bombe solo da capopattuglia in su |
| S, N | si accetta o si rifiuta una proposta |
| D, W | a domani; una settimana |
| Invio, R, P in officina | si prende quella macchina; revisione del motore; precedenza |
| L, T | si chiede una licenza; dalla pagina del reparto, un trasferimento |
| Canc due volte | il foglio va in archivio: non si cancella niente. Vale anche per un foglio che non si legge, che il gioco non sovrascrive mai |

### Nell'editor di missioni

| Tasto | Effetto |
|---|---|
| N, M | una missione nuova; si modifica quella scelta (di una del gioco si fa una copia) |
| Tab | i fogli: missione, voi, voli, a terra, scopi, eventi |
| topo, o frecce e Invio | si posa e si sposta sulla carta; la rotella avvicina |
| F5 | si prova in volo |
| Ctrl Z, Ctrl Y, Ctrl S | indietro, avanti, salva |
| I, E, Ctrl C, Ctrl V | importa, esporta, copia e incolla il testo |

### Fra i joystick (F2)

| Tasto | Effetto |
|---|---|
| Invio, Canc, R | si assegna il comando muovendolo; si toglie; si rovescia |
| Tab, frecce | zona morta, curva, corsa |
| G | la guida: un comando alla volta; Invio salta quello che non si ha |
| C, S | si calibra; si salva |
| P | i profili: Invio lo usa, N ne copia uno, V ne comincia uno vuoto, M cambia nome, Canc lo butta, I importa, E esporta, O apre la cartella |

### Nel foglio di carico

| Tasto | Effetto |
|---|---|
| su, giù | la voce |
| sinistra, destra | meno, più |
| R | il carico di regola |
| Invio, Esc, F6 | si torna, col carico scelto |

### Nei duelli

| Tasto | Effetto |
|---|---|
| su e giù | lo scontro, o il pilota da sfidare |
| destra e sinistra | il vostro posto; nella sfida libera cambiano la voce scelta |
| PagSu, PagGiù | nella sfida libera: aereo, giorno, inizio, quota, gregari |
| Tab | dagli scontri veri alla sfida libera |
| Invio | si parte |
| F3, Esc | si chiude |

### Nel rapporto

| Tasto | Effetto |
|---|---|
| spazio | pausa |
| frecce destra e sinistra | fatto seguente, fatto precedente |
| frecce su e giù | velocità, da 0,25 a 16 volte |
| + e − | carta più vicina, più lontana |
| Tab | foglio: rapporto, telemetria, momenti |
| L | le lastre: una alla volta con la lente, poi il mosaico |
| X, F9 | la pagina a raggi X, poi un ferito dopo l'altro |
| S | salva il volo e la cartolina |
| mouse | si clicca su riquadri, linea del tempo e fogli |

Un volo salvato si riapre così:

```bash
engine/build/ali-di-rame --rapporto volo.volo
```

## Strumenti

| Programma | A che serve |
|---|---|
| `build/banco` | masse, salita, velocità, resistenze |
| `build/scenari` | vite, picchiata, richiamata, incendio, contraerea, atterraggi |
| `build/officina` | fotografa modelli e scene senza finestra |
| `build/campo` | fotografa mezzi, pezzi e uomini a terra |
| `build/piazzale` | prove dei mezzi: marcia, frenata, cadenza, raffiche, granate |
| `engine/filmato.sh <cartella>` | gira le scene a terra e le unisce in un MP4 (serve ffmpeg) |
| `engine/ripresa.sh <cartella>` | gira il gioco vero, dalla cabina al rapporto, e ne fa un MP4 col sonoro (serve ffmpeg) |
| `build/ascolta <scena> <file.wav>` | registra una scena di laboratorio come la sente il pilota, con i livelli in decibel |
| `engine/strumenti/spettro.py` | spettrogrammi di più registrazioni in un foglio (vuole numpy, scipy, Pillow) |
| `build/cronometro` | tempo di processore di ogni tappa di un quadro, anche in duello |
| `engine/strumenti/enciclopedia/genera.py` | dai testi `.voci` alle pagine dell'enciclopedia |
| `engine/strumenti/enciclopedia/foto.py <originali> <cartella>` | dalle foto d'archivio alle stampe del libro, coi crediti (vuole Pillow) |
| `engine/strumenti/enciclopedia/riprendi.py` | il contrario: dalle pagine corrette ai testi `.voci` |
| `tools/suoni.py <spari> <colpi> data/suoni` | dalle riprese originali ai campioni del gioco (vuole numpy, scipy) |
| `build/prove` | 648 prove automatiche (`engine/prove.sh`) |

## Quanto è vero

I dati stanno in `data/`, in file TOML che si leggono e si cambiano. Ogni valore porta il segno **[F]** fonte, **[C]** calcolato, **[S]** stima dichiarata. Le fonti sono nei dossier: [aerei e contraerea](docs/ricerca/01_primi_due_caccia_e_flak.md), [mezzi e uomini](docs/ricerca/02_mezzi_di_terra_e_uomini.md), [danno, cabine e teatro](docs/ricerca/03_danno_cabine_rapporto.md), [suono](docs/ricerca/04_suono.md), [sortita](docs/ricerca/05_sortita.md), [balistica e materiali](docs/ricerca/07_balistica_materiali.md), [meteo](docs/ricerca/08_meteo.md), [assi, gradi, tattiche](docs/ricerca/09_assi_gradi_tattiche.md), [altri aerei ed equipaggi](docs/ricerca/10_aerei_equipaggi.md), [reparti](docs/ricerca/11_reparti_ricognizione_bombardamento.md), [il fronte vivo](docs/ricerca/12_fronte_vivo.md), [osservatore, lastre, retrovie](docs/ricerca/13_osservatore_lastre_retrovie.md), [notte e informatori](docs/ricerca/14_notte_informatori.md), [il Caproni](docs/ricerca/15_caproni.md), [Brandenburg notturno](docs/ricerca/16_brandenburg_notturno.md), [Aviatik D.I](docs/ricerca/17_aviatik_d1.md), [UFAG C.I](docs/ricerca/18_ufag_c1.md), [SPAD VII](docs/ricerca/19_spad7.md), [Phönix](docs/ricerca/20_phonix_d1.md), [assi e duelli](docs/ricerca/21_assi_e_duelli.md), [Sopwith Camel](docs/ricerca/22_sopwith_camel.md), [carriera e obiettivi](docs/ricerca/23_carriera_obiettivi.md), [armi e spari](docs/ricerca/24_armi_e_spari.md), [effetti a terra](docs/ricerca/25_effetti_a_terra.md), [carico e peso](docs/ricerca/26_carico_e_peso.md), [Phönix C.I](docs/ricerca/27_phonix_c1.md), [SPAD XIII](docs/ricerca/28_spad13.md), [che cosa manca al fronte](docs/ricerca/29_mezzi_mancanti.md), [armi personali e razzi](docs/ricerca/30_armi_personali_e_razzi.md), [Phönix D.II](docs/ricerca/31_phonix_d2.md), [ambulanze e ospedali](docs/ricerca/32_sanita.md), [Nieuport 11 e Ancillotto](docs/ricerca/33_nieuport11.md), [guerra a terra](docs/ricerca/34_guerra_a_terra.md), [comandi](docs/ricerca/35_comandi.md), [la linea che si muove](docs/ricerca/36_linea_mobile.md), [reparti tedeschi](docs/ricerca/46_reparti_tedeschi.md), [rilievo](docs/ricerca/47_rilievo.md), [passo, spari e lavori in corso](docs/ricerca/48_dopo_il_trailer.md), [crateri](docs/ricerca/49_crateri.md), [piloti, figure e segnali](docs/ricerca/50_piloti.md), [corpi e condotta a terra](docs/ricerca/51_corpi_e_condotta_a_terra.md), [nubi, agguati e acqua](docs/ricerca/52_nubi_agguati_e_acqua.md), [fuoco e schianti](docs/ricerca/53_fuoco_e_schianti.md).

- **Tarati** sui dati storici: velocità massima, carichi di rottura, velocità di picchiata. Coincidono perché li imponiamo.
- **Controllati**: massa, superficie e tempi di salita, entro il 15 %. Fa eccezione l'Aviatik, che ai primi mille metri arriva venti secondi dopo quello vero.
- **Controllati** nel suono: assorbimento dell'aria (norma ISO), rumore dell'elica (misure NACA, entro 5 dB), spettro dello scarico (manuale militare americano, entro 5 dB fra 63 e 1000 Hz).
- **Tarata** su una tabella militare dell'epoca: la penetrazione delle pallottole in legno, ferro e terra.
- **Tarato** sui registri di due squadriglie: quanto vola il fronte. La 70ª fece 1.357 voli nel 1918, la simulazione gliene dà fra 1.300 e 1.335.
- **Stime**: probabilità d'incontro e di colpire nella guerra degli altri, riconoscimento delle vittorie, livelli di colpi a segno, fuoco, tela che sbatte, coordinate della carta del Piave (errore atteso 300–800 m), posto di alcuni strumenti, probabilità d'incendio, resistenza dei singoli giunti, piazzole, colori dei mezzi. L'elenco completo è in ogni dossier.
- **Di fantasia**: i volti dell'albo, anche per le persone vere, e i nomi di chi le fonti non nominano.

## Che cosa manca

- **Reparti** francesi, idrovolanti austro-ungarici e mare aperto. Dei tedeschi manca la carriera.
- **Rilievo**: un punto ogni cento metri, contato dalla pianura vicina e non dal mare; le creste più strette sono smussate. Il vento non segue le valli, e non ci sono teleferiche.
- **Aviatik**: strumenti e scarico sono ricostruiti per analogia; mancano le serie 238 e 338.
- **SPAD VII**: chi attacca dall'alto è al sicuro, ma conclude di rado. La data italiana del motore da 180 cavalli è una stima.
- **SPAD XIII**: il disegno della mimetica, la data italiana del motore da 220 cavalli, quanti ne volassero nella 91ª mese per mese e i tempi del riduttore che cede sono stime. Il parabrezza ha tre lastre, perché con le due dello Smith la cerniera cadeva sulla mira.
- **Phönix D.I**: la tavola degli strumenti è una stima, perché fotografie non se ne trovano; mancano le livree della 14/J e della 60/J e la versione fotografica.
- **Phönix D.II**: l'abitacolo viene da quello di un D.III, la livrea in parte da un profilo ipotetico; i pesi dei pezzi sono stime.
- **Nieuport 11**: matricola, colori, numero dei tamburi e tempo del cambio sono stime. Nella fotografia dopo il 5 dicembre la mitragliatrice non si vede: noi l'abbiamo lasciata. Guardando in su durante il cambio, la mano non c'è.
- **I tre palloni di Ancillotto**: ora, quota e difese sono nostre; caccia di scorta non ce ne sono, perché nessuna fonte ne parla.
- **Sanità**: solo tre ospedali hanno un posto documentato; ambulanze austro-ungariche a motore non ce ne sono, perché non si sa com'erano.
- **Sopwith Camel**: il posto esatto degli strumenti, il fattore di carico e gli effetti della miscela sono stime; il segno del 45 Squadron non è dipinto, perché una descrizione sicura non l'abbiamo trovata.
- **UFAG**: la tavola degli strumenti è una stima; mancano le macchine costruite dalla Phönix.
- **Phönix C.I**: la tavola degli strumenti è una stima; c'è solo la livrea del 121.17, e mancano la radio e il supporto per la macchina fotografica.
- **Caproni**: ai 4.000 metri ci mette il doppio del tempo storico; il cruscotto è in gran parte ricostruito, perché le fonti ne dicono poco.
- **Duelli**: del 19 giugno 1918 si vola la versione austro-ungarica; quella italiana, il fuoco da terra, è raccontata e non simulata. Chi fossero alcuni avversari, quote e posizioni sono stime, dichiarate in gioco.
- **Carriera**: le soglie di merito e anzianità sono stime.
- **Carico**: quanta scelta avesse davvero un pilota non lo dice nessuna fonte trovata; le miscele dei nastri e la corsa di decollo sono stime.
- **Razzi**: che lo SPAD VII ne portasse sei è documentato, ma non per un reparto italiano. Sul Nieuport 11 di Ancillotto se ne contano otto in fotografia. Spinta, sbandata e probabilità di accendere sono stime.
- **Moschetto**: cadenza, dispersione e cartucce a bordo sono stime. La pistola del pilota non c'è: per il 1917-18, su questo fronte, non ne abbiamo trovato prove.
- **Corpi e feriti**: flussi di sangue, tempi di morte e quote di chi soccorre sono stime; gli ordini italiani e austro-ungarici per le colonne sotto attacco aereo non li abbiamo trovati. Le grida non ci sono, gli arti perduti non restano per terra, infezioni e gas non sono simulati ([dossier 51](docs/ricerca/51_corpi_e_condotta_a_terra.md)).
- **Incendi a terra**: i ritmi del fuoco sono stime.
- **Scoppi in volo**: i racconti dell'epoca dicono che succedeva, non quante volte. La frequenza nel gioco è una stima.
- **Mod**: cambiano gli aerei che ci sono, non ne aggiungono di nuovi. Valgono dopo un riavvio del gioco.
- **Joystick**: nessun profilo è stato provato sull'apparecchio vero; l'ordine degli assi è confermato da fonti solo per il TCA Sidestick.
- **Officina**: tempi e soglie sono stime; i piloti che non volano con chi gioca consumano le macchine, ma non restano a terra se mancano.
- **In programma**: l'inventario di quello che c'è da provare, studiare e fare è in [docs/PROSSIME_REVISIONI.md](docs/PROSSIME_REVISIONI.md); la visione d'insieme in [docs/00_VISIONE.md](docs/00_VISIONE.md).

## Licenza

GPL-3.0 per il programma e i dati. Le fotografie d'archivio in `data/enciclopedia/foto` vengono da Wikimedia Commons e restano con la loro licenza: 19 di pubblico dominio, 3 CC BY 2.5, 1 CC BY 4.0, 1 CC BY-SA 4.0. Autori, date e pagine originali sono in [CREDITI.md](data/enciclopedia/foto/CREDITI.md) e, nel gioco, alla voce «Le fotografie d'archivio».

Gli spari in `data/suoni` vengono dalla [Free Firearm Sound Library](https://archive.org/details/FreeFirearmSoundLibrary) di Still North Media (Ben Jaszczak, Brian Nelson, Kevin Heras, Matthew Nanney), CC0 1.0. Sono fucili di quei calibri, non le armi di bordo del 1917-18: verosimili, non autentici. Colpi a segno, rotture, schianti e schizzi vengono da riprese di [BigSoundBank](https://bigsoundbank.com) di Joseph Sardin, CC0 anche queste: stoffa strappata, asce, rami, lamiere, una sedia che cade, un tuffo. Nessuno ha registrato un biplano colpito. Dettagli in [LICENZA.txt](data/suoni/LICENZA.txt).

[toml++](https://github.com/marzer/tomlplusplus) e [doctest](https://github.com/doctest/doctest) stanno in `engine/terzi` con la loro licenza MIT; SDL3 ha licenza zlib.

## Il gioco di prima

Questo repo è nato con un gioco per il browser che portava lo stesso nome. È ancora qui, intero: nel ramo [web-1917](https://github.com/Indr1d-C0ld/Ali-di-Rame/tree/web-1917) e nel tag [v0.1.0](https://github.com/Indr1d-C0ld/Ali-di-Rame/tree/v0.1.0). Il simulatore ne ha preso nome, idee e fonti, non il codice.
