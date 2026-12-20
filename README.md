# Ali di Rame

**Autunno 1917 · Simulatore di volo sul fronte italiano · Pixel art a 256 colori**

[Scarica la versione v0.1.0](https://github.com/Indr1d-C0ld/Ali-di-Rame/archive/refs/tags/v0.1.0.zip) · [Manuale italiano](output/pdf/Ali-di-Rame-IT.pdf) · [English manual](output/pdf/Ali-di-Rame-EN.pdf) · [Fonti e crediti](CREDITI.md)

![Ali di Rame, un biplano sulla valle al tramonto](docs/images/menu.png)

Il ponte di Selva è sotto tiro. Per osservarlo devi scendere sotto i 320 metri, tenere le ali quasi orizzontali e trovare il momento giusto per passare sul fiume. Una volta raccolte le informazioni, resta da riportare a casa il tuo SPAD.

**Ali di Rame** è un omaggio indipendente ai simulatori di volo degli anni Novanta. Si vola dall'abitacolo, con una scena di 480 × 270 pixel, strumenti animati e comandi per guardarsi attorno. La valle di Selva, i reparti e gli ordini di missione sono immaginari. Le [note storiche](#criteri-storici-e-limiti) spiegano quali caratteristiche derivano dalle fonti e quali sono scelte di gioco.

> **English** — A cockpit-view WWI flight simulator set on the Italian front. Download the ZIP, extract it and open `index.html` in a modern browser. The interface is in Italian. The [English flight manual](output/pdf/Ali-di-Rame-EN.pdf) covers controls, missions and aircraft.

## In volo in un minuto

1. **Estrai lo ZIP** e apri **`index.html`** in un browser moderno. Il gioco funziona offline. Su telefono usa lo schermo in orizzontale.
2. Scegli **Il ponte di Selva** e premi **Invio**. Attiva la guida assistita con **A**.
3. Quando leggi **OSSERVA**, premi **Spazio** o tocca **AZIONE**. La guida di rientro si attiva dopo la conferma.
4. Per passare al volo manuale usa le frecce. Consulta la [tabella dei comandi](#il-primo-passaggio) o configura il [joystick](#joystick-opzionale--u) con **U**.

**Conserva la carriera.** Prima di aggiornare, cambiare browser o spostare il gioco, apri il Diario con **G** ed esporta ciascun pilota in JSON. Il browser associa i salvataggi al contesto in cui apri il gioco.

| Osservazione sul fiume | Intercettazione in virata |
| :---: | :---: |
| ![Il ponte visto dal posto di pilotaggio](docs/images/selva.png) | ![Contatti in quota sopra la valle](docs/images/intercettazione.png) |

## Scegli la tua sortita

| Dal menu | Cosa puoi fare |
| --- | --- |
| **L** · [Circolo degli aviatori](#circolo-degli-aviatori) | Segui le lezioni, sfida un asso in duello e consulta i 100 traguardi da sbloccare. |
| **Z** · [Hangar](#hangar--z) | Confronta SPAD VII, Nieuport 17, Hanriot HD.1, SAML S.2 e Caproni Ca.3 prima di scegliere il mezzo. |
| **X** · Sortita rapida | Genera una missione per volare subito. |
| **N** · [Sala operazioni](#sala-operazioni) | Prepara uno scenario, salvalo in JSON e condividilo con altri piloti. |
| **G** · [Diario](#la-carriera-nella-valle-di-selva) | Segui lo storico del pilota e le conseguenze delle sortite nella valle. |

![Preparazione di una missione nell'editor](docs/images/editor.png)

## Oltre il caccia monoposto

Passa al [posto del mitragliere](#prima-sortita-con-equipaggio), prova la [fotografia manuale](#fotografia-manuale) o studia un velivolo in [Officina](#officina). In volo, un danno può cambiare la risposta ai comandi. La guida spiega come riconoscere i [cedimenti](#cedimenti-e-incendi) e affrontare un [rientro di emergenza](#emergenze-in-volo).

| Postazione difensiva | Hansa-Brandenburg C.I | Albatros D.III in sezione |
| :---: | :---: | :---: |
| ![Visuale del mitragliere](docs/images/gunner.png) | ![Biposto in Officina](docs/images/ci.png) | ![Struttura dell’Oeffag](docs/images/oeffag.png) |

## Sviluppo e contributi

Il file [index.html](index.html) contiene il sorgente HTML, CSS e JavaScript. La scena usa Canvas, modelli poligonali e sprite procedurali. Il suono usa Web Audio. [Selva.mid](Selva.mid) contiene il tema musicale. Puoi modificare il sorgente e ricaricare la pagina senza compilare. Per provare il gioco tramite HTTP locale, dalla cartella estratta esegui

```sh
python3 -m http.server 8000 --bind 127.0.0.1
```

Apri `http://127.0.0.1:8000/`. Per [segnalare un problema](https://github.com/Indr1d-C0ld/Ali-di-Rame/issues), indica versione, browser, periferica, velivolo, missione e passi per riprodurlo. Per correzioni storiche, includi la fonte e la variante del mezzo interessata.

## Licenza

Il codice è distribuito con [GNU GPL versione 3](LICENSE) (`GPL-3.0-only`). I cinque campioni sonori di terzi incorporati nel gioco conservano le rispettive licenze. Consulta [CREDITI.md](CREDITI.md) per attribuzioni, provenienza e condizioni di riutilizzo.

---

## Circolo degli aviatori

**L** apre il Circolo dal menu. **G** seleziona il pilota nel Diario. Per aggiornare il gioco conserva una copia JSON di ogni pilota usando **Esporta** prima di sostituire o spostare il file HTML. Il salvataggio dipende dal browser e dal percorso locale.

- **Traguardi** raccoglie 100 distintivi individuali. Il lucchetto nasconde immagine, nome e condizione. Dopo lo sblocco compare la data di riconoscimento. Avvisi silenzia le notifiche. Le imprese di missione si basano sui voli ordinari conservati nello storico. Le assegnazioni restano nel diario anche dopo lo scorrimento delle ultime 60 registrazioni. I vecchi profili recuperano quanto documentato, senza retrodatazione.
- **Scuola**, anche con **T**, offre 16 lezioni a scelta. Inizia dalla cabina e segui le consegne. Nella prova di virata punta a 090° e controlla la quota. Il cambio di lastra si completa in circa un secondo e mezzo. Nella prova di segnali aspetta la conferma del gregario prima di cambiare di nuovo ordine. La scuola conserva i brevetti e lascia intatti i record.
- **Duello** propone dodici sfide immaginarie a partire da episodi e velivoli storici. Scegli un caccia nell’hangar con Z. Se hai un pluriposto, ricevi lo SPAD VII. Per i primi sei secondi i contendenti si salutano passando affiancati a distanza di sicurezza, con armi bloccate. Poi A assiste la virata e Spazio apre il fuoco. Un ritiro senza abbattimento vale una prova persa. Il simulatore riconosce anche la distruzione entro 25 secondi da un colpo del giocatore. La familiarità sale a ogni sfida conclusa contro lo stesso avversario. A dieci scontri la frequenza di rivalutazione tattica aumenta del 10%. Le cifre sono parametri ludici.
- **Albo** ordina gli assi per vittorie nelle sfide contro il pilota attivo. Nella scheda Duello le vittorie sono quelle del giocatore. **R** mantiene le due graduatorie di servizio. Scuola, duello e pattuglia non alimentano le vittorie confermate di carriera.
- **Comando** permette il trasferimento immediato fra Selva, Prati di ponente e Campo del larice. La scelta vale nelle pattuglie del profilo. I sei ordini della campagna mantengono le sedi e la logistica proprie. Il reparto parte in volo. A fine intercettazione porta l’aereo entro 170 m dal campo sotto 100 m e 150 km/h, ali livellate e carrello efficiente. A assiste il rientro. Il conteggio dei superstiti avviene quando rientra il capopattuglia.

| Grado | Ordini riusciti | Aerei compreso il giocatore |
|---|---:|---:|
| Aspirante | 0 | 1 |
| Sottotenente | 2 | 1 |
| Tenente | 4 | 2 |
| Capitano | 6 | 3 |
| Maggiore | 6 e almeno sei pattuglie riuscite con gregari | 5 |

Scegli cuneo, scalare a destra o colonna. Durante la pattuglia **Z** o il pulsante a sinistra trasmette un segnale. La frazione indica quanti gregari lo vedono. Oltre 520 metri il segnale si perde anche col sereno. Nebbia e pioggia riducono la portata. Attendi che il segnale sia eseguito. Il successivo può sostituirlo.

| Ordine | Risposta |
|---|---|
| Allargare | Aumenta la distanza tra velivoli. |
| Attaccare | Insegue il contatto più vicino e spara a raffiche se la linea è libera. |
| Coprire | Prende quota e interviene contro minacce entro 340 m dal capo. |
| Serrare | Riduce la separazione. |
| Seguire | Riprende la distanza di partenza. |

Un gregario con carburante in riserva, danni gravi o munizioni esaurite può lasciare la formazione. L’avaria motore innesca una discesa. I gregari partecipano alle collisioni e possono essere colpiti dal nemico. I compagni sono esclusi dal tiro amico.

### Rimessa e ordini di pattuglia

Apri **L → Rimessa**. I nove caccia hanno matricola, usura, uscite e lavori propri. Usa **Assegna al capo** per riservare una macchina pronta. Con **Scelta automatica** il capo cerca un caccia del tipo scelto in Hangar, poi il primo disponibile. I gregari ricevono di preferenza lo stesso tipo. Il registro conserva le ultime 60 assegnazioni concluse. I vecchi profili ricevono una dotazione nuova.

- Ogni squadra può dedicare otto ore a una macchina per turno. Prima il motore, poi la cellula e infine il carrello. La priorità prevale sui lavori brevi. Il trasferimento impegna Bellini per un turno e riporta il settore su Locale.
- Il danno al rientro genera lavori dal turno seguente. Al 40% di usura scatta la revisione. A lavori finiti l’usura si azzera. Dopo una perdita arriva una nuova matricola in quattro turni. **Avanza un turno a terra** permette di riposare e riparare senza vittorie o uscite.
- In **L → Comando** scegli settore, quota e, quando hai gregari, numero di aerei, disposizione e ordine iniziale. Il totale include il capo. La carta mostra la rotta iniziale e i settori raggiungibili. Controlla in basso i nominativi e le matricole. In volo **Z** cambia ordine.
- In **Gregari** il morale modifica precisione e prontezza. L’intesa è la media dei legami con gli altri gregari scelti e riduce il ritardo ai segnali. Ogni coppia che rientra guadagna due punti in caso di successo o uno dopo una sconfitta, fino a venti. Un rimpiazzo ricomincia da zero.

Le regole di turno qui descritte riguardano il Comando. Dotazione, soglie, distanze e tempi sono parametri di gioco.

### Allarme e difesa di Selva

Quando **G → Allarme** sostituisce **G → Campo**, puoi partire direttamente dalla pista o già in quota. Per volare con fino a due gregari seleziona **Difesa del campo** prima del decollo. Riserva e Interdizione lasciano il pilota solo durante l’allarme. I comandi **Z** cambiano gli ordini visivi. Usa **A** per la rotta assistita, **Spazio** per il fuoco.

Gli osservatori segnalano da uno a tre velivoli. Se è presente un ricognitore, cerca di fotografare il campo. Puoi impedirne la consegna anche dopo il lampo. Una bomba già sganciata continua la caduta anche dopo la perdita dell’aereo. Per riuscire devi rientrare senza nuovi danni da bombardamento e senza lastre consegnate al nemico.

La sortita consuma un giorno più eventuali cure e riparazioni. Il risultato effettivo sostituisce la risoluzione astratta dell’incursione per quel giorno. Il Diario registra la difesa senza avanzare i sei ordini. Per ricevere un altro allarme occorre concludere una sortita ordinaria. In assenza di mezzi, scorte o bersagli idonei il pulsante resta Campo.

### Formazioni miste e osservatorio

In **G → Campo** oppure **G → Allarme**, scorri fino a **Osservatorio di Selva**. Le incursioni durante gli ordini sono attive inizialmente. Puoi disattivarle per il singolo pilota. La risoluzione giornaliera continua anche con l’opzione disattivata.

Dopo il primo giorno, durante gli ordini sul ponte, sulla colonna, sul pallone e sul campo avversario, gli osservatori possono segnalare una formazione da nord-est o nord-ovest. L’incursione dipende da scorte, disponibilità e informazioni raccolte. Il tuo ordine principale resta attivo. **Z** invia segnali ai gregari e **O** permette di sparare con l’arma frontale durante l’incursione, anche se **Spazio** è assegnato alla ricognizione. Il comando supplementare richiede una tastiera.

A Selva i meccanici e il carretto sono animazioni ambientali. La disponibilità dipende dalle scorte del reparto. I gregari decollano dalla striscia erbosa nelle partenze complete e nelle incursioni durante gli ordini. Le bombe già in caduta vengono risolte anche se il volo si conclude prima dell’impatto. Per gli aerei ancora in volo alla chiusura della sortita contano soltanto gli eventi già avvenuti.

Il primo aereo è un Hansa-Brandenburg C.I con bomba. Un secondo biposto può fotografare un impianto e portare la lastra oltre il settore. L’Aviatik D.I, quando presente, copre i biposti dall’alto. Le informazioni fotografiche durano quattro giorni e aumentano la priorità dell’impianto. Un obiettivo distrutto viene escluso. Danni recenti e stato delle scorte orientano la scelta degli obiettivi. Tempi e priorità sono ipotesi di gioco.

Le due varianti IA sono consultabili con **E** nelle due lingue e nelle tavole 51 e 52 dell’Officina. Dimensioni di riferimento e ruoli provengono dalle schede [Hansa-Brandenburg C.I](https://aircraftinvestigation.info/airplanes/Hansa-Brandenburg_C.I.html) e [Aviatik D.I](https://www.museumofflight.org/Exhibits-and-Events/Aircraft/aviatik-berg-di). Le geometrie derivano dai modelli interni, con modifiche alle proporzioni, agli equipaggiamenti e ai volumi di collisione.

### Reparti avversari e struttura alare

Apri **G → Campo** (oppure **Allarme**) e scegli **Reparti avversari**. La consultazione è facoltativa e rivela anche informazioni che il tuo pilota non avrebbe potuto osservare. Le tre sezioni corrispondono agli hangar del campo avversario. Le denominazioni sono di fantasia.

| Distaccamento | Hangar | Compito abituale |
| --- | --- | --- |
| Cembro | Ovest | Bombardamento con Hansa-Brandenburg C.I |
| Nibbio | Centrale | Ricognizione con C.I e sostituzione del reparto di testa |
| Lince | Est | Scorta con Aviatik D.I |

Otto posti macchina e undici piloti ruotano indipendentemente. Il numero di velivoli posseduti comprende quelli in officina. Il comandante viene sostituito durante le indisponibilità. Fatica ed esperienza incidono sul comportamento dei piloti. Le perdite di biposti nelle ultime cinque assegnazioni favoriscono l’invio di una scorta. In caso di difficoltà di Cembro può subentrare Nibbio.

Per ogni hangar operativo il reparto ripara una macchina al giorno per un massimo di otto ore. Le consegne di aeroplani richiedono il ponte aperto, scorte e un hangar efficiente. Un aereo perduto viene sostituito dopo almeno quattro giorni, un pilota caduto dopo sei. Il registro conserva le ultime 60 assegnazioni complessive anche dopo i rimpiazzi. I tempi e le probabilità di perdita sono regole di gioco. Le precedenti carriere ricevono una dotazione compatibile con il totale avversario salvato.

I distaccamenti partecipano alle incursioni su Selva. Gli assi documentati conservano le proprie unità e disponibilità. Il registro mostra il loro stato nella carriera. Le normali missioni di caccia conservano la propria selezione di avversari.

Con **E** cerca *Albatros D.III (Oef.) 153* e scegli **Modello 3D → Struttura**. Dalla tavola 51 alla 53 puoi scoprire una semiala, ruotare il mezzo e provare i danni. Longheroni, centine e tiranti sono illustrativi. Le proporzioni di riferimento dell’Albatros derivano dalla tabella delle serie Oeffag in [J. Herris, Albatros Aircraft of WWI, vol. 4](https://flyingmachines.ru/Site2/Arts/Art29083.htm). Si tratta di una variante IA.

### Campo di Selva

Apri **G → Campo**. Prima del volo verifica matricola, integrità delle installazioni e pieno effettivo. Il limite più basso fra disponibilità e capacità delle cisterne determina il carico di benzina. Un minimo del 50% e un distacco esterno quando nessun caccia è disponibile permettono di continuare la carriera. Anche i pluriposto vengono da un reparto esterno.

La carriera condivide piloti e caccia con la Rimessa. Le cinque installazioni di Selva conservano i danni in volo e fra le sortite. Le pattuglie di Comando mantengono sedi e turni propri. In carriera l’officina fornisce da quattro a otto ore per squadra al giorno. Un’ora consuma un ricambio. La pioggia riduce le consegne. I genieri possono recuperare 20 punti su un edificio al giorno al costo di due ricambi.

| Ordine permanente | Effetto giornaliero |
| --- | --- |
| Difesa del campo | Fino a due gregari intercettano gli incursori. |
| Interdizione | Ogni gregario sottrae fino a sei unità di scorte al nemico con una riduzione della copertura difensiva. |
| Riserva | I piloti riposano e risparmiano benzina. Nessuna intercettazione. |

Un gregario impiega sei unità di carburante. Ogni rimessa sotto il 30% riduce di uno i posti di pattuglia. Le incursioni dipendono da scorte, velivoli disponibili, meteo e hangar avversari. Il ponte chiuso impedisce il rinforzo della forza aerea nemica. I bollettini conservano gli ultimi 60 giorni e distinguono gli equipaggi per nome e matricola. I voli autonomi fuori scena sono risolti a fine giornata, anche durante le cure. Nessuna vittoria automatica viene attribuita al giocatore. Quantità e tempi sono regole di gioco.

### Gregari e rotazione

**L → Gregari** mostra otto posti nel reparto. I piloti e i ritratti in pixel art sono di fantasia. Dal grado di tenente clicca sulle schede per dare precedenza ai preferiti. La stella indica la preferenza e lo sfondo scuro l’assegnazione effettiva. Se superi il limite del grado, l’ultima scelta sostituisce la più vecchia. **Rotazione automatica** cancella le preferenze. I posti liberi vanno ai piloti più riposati e, a parità di fatica, ai più abili. Il trasferimento sposta anche il reparto. Avvia la pattuglia da **Comando**.

- Un turno passa dopo ogni pattuglia conclusa, ogni giorno di carriera o avanzando a terra dalla Rimessa. Abbandonare il volo prima del risultato lascia il registro invariato.
- Ogni uscita aggiunge da 22 a 56 punti di fatica in funzione della durata e dei colpi sparati. Il riposo ne recupera 42. A 75 punti scatta un turno di riposo. Affaticamento ed esperienza modificano la risposta ai segnali, la manovra e la precisione.
- Un gregario illeso può cambiare velivolo. Se sopravvive alla perdita della macchina resta in osservazione per due turni. Una ferita con salute sotto il 75% richiede tre turni. Dopo la morte di un gregario il rimpiazzo arriva dopo quattro turni, con statistiche proprie. Se manca personale la pattuglia decolla a ranghi ridotti. Sono tempi di gioco.
- Il registro conserva le ultime 60 uscite individuali, incluse le vittorie dirette dei gregari. Il risultato è misurato alla conclusione della pattuglia del giocatore.

### Contatti

**L → Contatti** conserva gli ultimi 60 incontri di missione in cui un asso ha acquisito il contatto. Sono indicati impiego, ruolo, tempo del primo contatto, distanza minima dal giocatore, colpi dell’asso, centri del giocatore ed esito. Un abbattimento indicato qui non attribuisce automaticamente una vittoria al pilota.

Carriera e Comando hanno registri di disponibilità distinti. Un asso abbattuto esce dalla relativa serie. Un asso danneggiato può perdere una o due pattuglie successive o tornare disponibile dopo due o tre giorni di campagna. Le riparazioni della propria macchina possono intanto far trascorrere giorni di campagna. Volo libero e Piave alimentano la cronologia senza modificare tali disponibilità. Le sfide del Circolo restano indipendenti. Esporta il Diario per trasferire le registrazioni. I vecchi profili iniziano con i nuovi registri vuoti.

### Criteri e riferimenti

La valle, le soglie di promozione, gli effettivi per grado e i segnali sono convenzioni della simulazione. La [London Gazette del 1917](https://www.thegazette.co.uk/London/issue/30147/supplement/6256/data.pdf) testimonia pattuglie di più macchine nel servizio britannico. La [storia della 91ª](https://musei.difesa.it/allegati/Dalla%20Battaglia%20d%20arresto%20alla%20Vittoria/files/basic-html/page215.html) offre il contesto italiano. Queste testimonianze non fissano una tabella di comando per grado.

Gli aeromobili delle sfide sono varianti semplificate del modello di caccia. Gli abbinamenti attraversano fronti ed epoche. Le biografie nel Circolo e nell’enciclopedia rimandano alle fonti. Per i mezzi sono stati consultati anche i seguenti riferimenti.

- [Baracca e lo SPAD VII](https://www.museobaracca.it/il-museo-2/), [Brumowski e l’Albatros D.III](https://wwi-cookup.com/albatros/diii_oef/build_diii_ca.html), [Banfield e l’A.11](https://flyingmachines.ru/Site2/Crafts/Craft187639.htm).
- [Boelcke e l’Albatros D.II](https://www.aviationfilm.com/articles/boelcke/index.shtml), [Richthofen e il Dr.I](https://assets.rafmuseum.org.uk/documents/LargePrintGuides/Timeline.pdf#page=30), [Mannock e il S.E.5a](https://www.rafmuseum.org.uk/research/collections/royal-aircraft-factory-se5a/).
- [Barker e il Camel](https://www.biographi.ca/en/bio/barker_william_george_15E.html), [Little e il Sopwith Triplane](https://wm.awm.gov.au/watch/australian-military-aircraft).

## Prove di carico e cedimenti

In **O → Officina** seleziona uno dei cinque aerei pilotabili e premi **Prova di carico**. Premi di nuovo per cambiare esercizio. La sequenza confronta richiamata dolce, richiamata brusca, ala già lesionata e caduta da 1.800 m. La prova impone un profilo ripetibile, indipendente dal diario. Puoi ruotare il modello. Il pulsante successivo alla quarta prova ripristina la vista ordinaria.

In volo **C** mostra carico in g, pressione dinamica in kPa, parte più sollecitata e indice di fatica massimo. Il 100% accanto alla parte indica il raggiungimento del riferimento di gioco per la resistenza residua. Il tempo di esposizione conta. Una manovra molto brusca può superare la soglia di rottura immediata. In **Y** la regolazione della fatica agisce sull’accumulo. Il diario registra gli estremi e i cedimenti causati dallo stress. La fatica si azzera sul nuovo aereo della sortita successiva.

In picchiata alleggerisci la manovra quando compare l’avviso. Una perdita asimmetrica di pannelli può accentuare il rollio e compromettere gli alettoni. Il modello considera danni, montanti, spinta del vento, pressione dinamica, esposizione al fuoco e carico. Le soglie e la variabilità sono stime di simulazione.

Sullo **SPAD VII** il tasto **0** della fila superiore aziona la pompa manuale. Un serbatoio danneggiato perde carburante e pressione. Una corsa ogni 0,55 s al massimo può ripristinare temporaneamente la pressione. Assegna la funzione a un pulsante in **U**.

Nel pannello **T** controlla le precedenze e gli urti dei soccorsi con le altre unità. I bordi dei crateri possono danneggiare progressivamente il rodiggio dei veicoli in corsa. In Officina la Casa della valle presenta tre configurazioni di cedimento. Una parete già compromessa può cedere anche dopo la fine del bombardamento se ha perso un appoggio adiacente.

## Pallone e osservatore

Apri **O → Pallone frenato → Simula danni** per vedere il lancio. In volo una perdita di gas innesca il recupero al verricello. Se la cesta è integra e la quota lo permette, l’osservatore può lanciarsi. L’apertura del paracadute rallenta la discesa. Il vento sposta il punto di arrivo. La perdita del contatto con le batterie e la distruzione dell’involucro sono eventi distinti. Solo la seconda conclude l’attacco al pallone.

Nelle cinque cabine guarda in basso a destra per gli indicatori del motore. Sul Caproni sono tre. Sono ausili grafici della simulazione e non comandi azionabili.

## Fotografia manuale

Scegli il SAML S.2 con **Z** e il primo o il sesto ordine. In **Y** puoi rendere la fotografia obbligatoria. In aria **F** assegna l’osservatore alla fotocamera e attiva la guida. La postazione posteriore resta senza difesa mentre inquadri. L’obiettivo è il centro del ponte o della colonna. Sul Piave con obbligo fotografico riserva una lastra all’ultimo rilievo.

- **I J K L**, frecce, trascinamento oppure leva per orientare la macchina. **V** ripristina la verticale relativa all’aereo.
- **D** regola il tempo fra 1/50 e 1/400 di secondo. **G** varia il diaframma da f/4 a f/11. Con cielo sereno prova 1/100 e f/8. Cerca EV vicino allo zero, ali livellate e indicazione LEGGIBILE.
- **Spazio** espone una lastra. **N** ne inserisce un’altra in 1,35 s. **F** chiude il visore. Hai sei lastre per sortita. Un errore consuma la lastra. La valutazione considera quota, centratura, mosso, luce e foschia. Le lastre di panorama non assegnano l’obiettivo.
- **D** nel menu o **Lastre** in pausa apre l’album locale delle ultime dodici immagini. Seleziona un positivo per scaricarlo come PNG. L’album è separato dal profilo. Il diario registra i conteggi.

## Armi e inceppamenti

**R** in volo avvia un tentativo di sblocco dell’arma presidiata. Aspetta la fine dell’intervento e ripeti se serve. Il raffreddamento è separato. Gli osservatori IA provano da soli quando la difesa è attiva. In **Y** seleziona No, Variabili o DOS. Il rischio variabile parte dallo 0,115% per tentativo e cresce con calore, pioggia e danni. DOS usa le due soglie di gioco 2/512 e 35/256. L’intervento è più lento per l’arma alta del SAML. Le probabilità in volo sono stime. I guasti sono distinti per arma a bordo del velivolo del giocatore.

## Motori e strumenti

**Y → Motori · registrazioni locali** permette di associare a ogni aereo un campione a regime costante. Scegli il modello, imposta i giri/min della registrazione e poi seleziona un file audio leggibile dal browser da 1 a 30 secondi, massimo 12 MiB. La modifica è immediata. Ripristina sintesi elimina la sostituzione per quel modello. La pagina conserva i dati solo in memoria fino al ricaricamento.

Per impostazione predefinita i cinque profili sono sintetici. Il Caproni ha tre sorgenti distinte. Sui due caccia con motore rotativo, guardando verso il basso, la spia di vetro rende visibile il flusso di lubrificante simulato.

## Suono e musica

In **Y** regola separatamente motore, ambiente, traffico a terra, effetti e musica. Imposta Musica a zero per ascoltare soltanto il volo. **Suono spento** disattiva tutto. Scegli **Cerca uscite MIDI** per abilitare l’elenco delle porte e seleziona quella collegata al tuo MT-32. Il browser può chiedere accesso al dispositivo. La scelta vale per la sessione. Il comando **Salva .mid** esporta il tema anche senza modulo. Nel pacchetto trovi [Selva.mid](Selva.mid) e [crediti, licenze e fonti](CREDITI.md).

## Trasporti

**O** apre l’Officina. Con la freccia sinistra dalla prima scheda raggiungi direttamente l’ultima. **E** consente la ricerca per nome. Scegli **Simula danni** e premi **Caso** per confrontare tre guasti per ciascuna delle 28 unità. Sull’autobotte osserva ruote, motore e cisterna.

In volo **T → Rete** sospende la simulazione. Filtra la linea e seleziona un mezzo per leggere velocità, stato, distanza e integrità. **Ferrovia** e **Sanità** danno precedenza alla prossima richiesta di soccorso. Premi **T** o **Esc** per ripartire.

Le unità seguono cinque percorsi ciclici anche fuori campo. Un guasto può bloccare la linea, rallentare le consegne o produrre un incendio. Il carro munizioni, il convoglio merci e la teleferica riforniscono le batterie amiche. L’autobotte alimenta la riserva dei soccorsi motorizzati. Se la cisterna è perforata perde progressivamente liquido. I depositi trattengono fino a 24 unità di carburante e 96 di munizioni. In carriera entrambe le riserve passano al volo successivo. Il carico utile è una misura astratta. Il rapporto registra anche i danni provocati dal pilota a civili e sanitari.

Una squadra alla volta può prestare soccorso. Il tempo di viaggio dipende da distanza e pioggia. La squadra lascia il percorso e può subire danni in viaggio. In T segui lo schema del tragitto e poi la percentuale di riparazione. Le squadre cercano una via libera tra alberi, case, hangar e crateri. Se una nuova esplosione modifica la strada, ricalcolano il percorso. Per i battelli si fermano sulla sponda occidentale. Gli ostacoli sono approssimati e il traffico ordinario resta su linee prestabilite. Dopo una sortita le squadre vengono riallineate al percorso ordinario. In carriera posizione e integrità passano alla sortita successiva con riparazioni parziali fra i voli. Code, incendi e interventi in corso vengono ricalcolati o azzerati al cambio di missione. Le batterie, la fanteria, il convoglio della missione, la contraerea e i barconi del Piave mantengono le proprie dinamiche.

| Settore | Categorie presenti |
|---|---|
| Cielo | Caccia, ricognitori, bombardiere, pallone frenato, dirigibile |
| Fronte | Artiglieria campale, contraerea, postazione leggera, serventi, fanteria, genio, cavalleria |
| Persone e animali | Profughi, portaferiti, ciclista, cavalieri, mulo, carri a cavalli e a mano |
| Strada | Staffetta in moto, automobili, carrozza postale, autobus, autolettiga, autoblindo, trattrice, autobotte, recupero, autocarri civili e militari |
| Ferrovia e fune | Treno viaggiatori, merci, ospedale, teleferica |
| Fiume | Barca da pesca, chiatta, motoscafo di servizio, barconi militari |

Per osservare le nuove linee dalla cabina, guarda a ovest della base. Le strade corrono a circa 185 e 206 m, la ferrovia a 472 m e la teleferica a 686 m. Il traffico fluviale segue il corso d’acqua. Posizioni e orari sono di fantasia. L’inventario copre le famiglie previste per questa mappa, senza pretesa di censire tutti i veicoli storici.

## Prima sortita con equipaggio

**Z** apre l’hangar. Scorri fino al **SAML S.2** e scegli la ricognizione sul ponte. F apre il mirino a lastre. Nella modalità facoltativa puoi anche confermare il ponte dal posto pilota con Spazio. In volo libero dalla fase di pista, **X** alterna pilota e osservatore. La guida automatica segue l’ordine mentre presidi l’arma. Punta con frecce o leva, ricentra con **V** e spara a raffiche con **Spazio**. Il rosso segnala un ostacolo della cellula. Le lezioni restano al posto pilota.

Per il **Caproni Ca.3** prova il quarto ordine, **Campo avanzato**, con partenza in volo. Anticipa le virate. **A** attiva la guida. Al segnale SGANCIA premi **B**. **X** passa da pilota a coda, prua e di nuovo pilota. Il trimotore è privo dell’arma fissa del caccia. Puoi assegnare cambio posto e sgancio ai pulsanti del joystick. Il rapporto registra i colpi delle due postazioni e gli sganci.

In **Y → Aiuti visivi** il profilo Standard nasconde il rombo, la freccia fuori campo e la distanza degli altri velivoli, anche nei duelli. Le posizioni degli aerei sulla mappa e i dati sugli avversari nel rapporto sono disattivati separatamente. Per riattivare solo il rombo con distanza e freccia, scegli **Rombo e distanza aerei → Sì → Applica**. Il mirino del pilota e i riferimenti di pista e degli obiettivi terrestri hanno comandi indipendenti. Addestramento abilita i cinque aiuti, Esperto li spegne. Le preferenze si salvano nel browser.

**Y** apre 35 regolazioni, anche a simulazione in pausa durante il volo. Modifica Standard, Addestramento o Esperto e premi **Applica**. Per osservare il bombardamento dalla coda attiva **Sgancio IA in guida**. Difesa IA sorveglia gli avversari in volo. IA aggressiva abilita la prua anche contro il pallone e gli aerei parcheggiati. Fuoco sospeso disattiva il tiro autonomo. La scelta del posto iniziale vale dal volo successivo.

## Hangar · Z

Premi **Z** nel menu oppure seleziona il nome del velivolo in basso a destra. Premi **Scegli** sulla scheda e avvia l’ordine. La scelta resta nel browser e vale per la scuola, la carriera, i sei ordini e il volo rapido. **N → Velivolo** imposta l’aereo per una missione personalizzata. I vecchi piani e registri privi del campo aircraft usano lo SPAD VII. Puoi cambiare aereo prima della sortita, senza vincoli di inventario di squadriglia.

| Aereo | Massa totale | Superficie | Velocità simulata | Salita stimata | Rotazione |
|---|---:|---:|---:|---:|---:|
| SPAD VII | 705 kg | 17,85 m² | 197 km/h | 9,6 m/s a 120 km/h | 94 km/h |
| Nieuport 17 | 580 kg | 15 m² | 159 km/h | 6,4 m/s a 100 km/h | 90 km/h |
| Hanriot HD.1 | 630 kg | 17,5 m² | 183 km/h | 7,8 m/s a 101 km/h | 86 km/h |
| SAML S.2 | 1.395 kg | 39 m² | 162 km/h | 5,8 m/s a 113 km/h | 90 km/h |
| Caproni Ca.3 | 3.000 kg | 95,64 m² | 121 km/h | 2,6 m/s a 94 km/h | 83 km/h |

Le stime della simulazione usano massa a pieno carico, 100 m di quota e aria calma. Il rateo è la potenza in eccesso divisa per il peso. **C** mostra massa corrente e velocità verticale. **R** registra anche il picco istantaneo, che può includere una richiamata. La risposta in rollio indica il tempo per raggiungere il 90% dell’inclinazione richiesta in condizioni ideali.

Lo SPAD privilegia velocità e robustezza. Il Nieuport ha montanti a V, un piano inferiore stretto e la risposta laterale più rapida. L’Hanriot ha diedro superiore e carico alare più basso. Sui rotativi il quadro mostra il calore relativo e i danni ai cilindri riducono la potenza. La singola Vickers e la dotazione di munizioni sono uniformate ai fini del gioco. Le cabine sono interpretazioni, i coefficienti strutturali sono stime e la geometria dei volumi è semplificata.

Le masse, le superfici e le velocità di riferimento provengono dalle schede dell’Aeronautica Militare per [SPAD VII](https://www.aeronautica.difesa.it/2023/10/04/spadvii/), [Nieuport 17](https://www.aeronautica.difesa.it/2023/10/05/nieuport_17_b/) e [Hanriot HD.1](https://www.aeronautica.difesa.it/2023/10/09/hanriot_hd1/). Per l’apertura dell’Hanriot si veda anche la [scheda Hanriot-Macchi](https://www.wardrawings.be/WW1/Files/2-Airplanes/Allies/Italy/1-Fighters/Hanriot-HD1.htm). Le velocità pubblicate dipendono da quota e versione. Il valore storico SPAD di 204 km/h si riferisce a 3.000 m, oltre il limite di quota del gioco.

## Joystick opzionale · U

1. Collega il TCA Sidestick Airbus Edition. Apri **U → Joystick** dal menu o in pausa e premi un pulsante fisico con la finestra attiva. Scegli il dispositivo e spunta **Attiva in volo**.
2. Il profilo di partenza usa A1 per il rollio, A2 per il beccheggio, A3 per la torsione e A4 invertito per il gas. Con **Rileva** muovi un solo comando per volta. Controlla che tirare la leva produca un valore positivo e che il gas salga da 0 a 100%. Se necessario usa **Inverti**. Se blocchi la torsione puoi mettere il timone su Off e usare Q/E.
3. Rilascia la leva e premi **Centra leva**. Con **Calibra corsa** percorri i limiti di tutti i comandi e fermati al minimo della manetta prima della zona di inversione. Premi **Termina corsa**. La zona morta iniziale è 6%, la curva 32%. Aumentare la curva addolcisce la risposta vicino al centro.
4. B1 aziona il grilletto o l'osservazione, B2 ricentra, B3 alterna l'assistenza, B4 pausa e ripresa, B5 danni, B6 mappa, B7 emergenza. Puoi cambiare i pulsanti nella sezione espandibile. **Canc** libera una funzione selezionata. Per il POV usa A5/A6 se disponibili, l'opzione a otto vie per i browser che espongono i valori da −1 a +1 in otto passi, oppure assegna pulsanti alle viste. Disattiva gli assi inutilizzati.
5. Premi **Salva e chiudi**. Le impostazioni restano nel browser per identificativo del dispositivo. Per prendere la manetta muovila di circa il 2% della corsa. W/S restituiscono il gas alla tastiera finché muovi di nuovo la manetta. Leva e timone fuori zona morta disinseriscono la guida. Lo scollegamento mette in pausa il volo.

Il gioco usa la [Gamepad API](https://developer.mozilla.org/en-US/docs/Web/API/Navigator/getGamepads). Se il browser non espone il dispositivo, verifica il riconoscimento nel sistema operativo e consulta il [supporto Thrustmaster](https://support.thrustmaster.com/en/product/tca-sidestick-airbus-edition-en/). Tutte le missioni restano accessibili senza joystick.

## Piani alari

**T → Ala lesa** avvia una planata di addestramento con cedimento dell'estremità inferiore sinistra. **C** distingue i quattro pannelli e i montanti esterni per lato. **4/6** mostrano le ali, **V** centra. I colpi attraversano il vuoto fra i piani e il cedimento del piano superiore riduce anche l'efficacia dell'alettone. In **R** trovi lo stato finale dei pannelli per le nuove sortite registrate.

## Guardarsi attorno

In volo usa le cifre della tastiera o il tastierino numerico. **2** abbassa lo sguardo sul quadro, **4/6** sulle ali, **1/3** verso la coda, **7/9** sulle diagonali anteriori, **8** verso l’alto, **5** o **V** al centro. Puoi anche trascinare o usare J L I K.

In alto leggi velocità in km/h, quota in metri e giri al minuto. Sotto trovi tempo trascorso nella sortita, pressione relativa dell’olio, bussola, temperatura dell’acqua o calore del rotativo e carburante. La pressione e la temperatura sono stime di gioco. Il quadro combina lancette e letture numeriche. La scelta degli strumenti considera anche la [tavola SPAD VII del manuale di Rise of Flight, p. 88](https://shared.fastly.steamstatic.com/store_item_assets/steam/apps/244050/manuals/ROF_Manual_English_133c_rev1.pdf?t=1742807805#page=88), riferimento comparativo di simulazione. La disposizione è originale.

Il pilota ha due volumi per testa e busto. Il carrello ha volumi per ruote, asse e gambe, con integrità comune. L’elica in moto occupa il disco spazzato, da ferma le pale. Proiettili e urti fra biplani usano questi volumi anche in virata. Le parti staccate cessano di intercettare altri colpi.

## Emergenze in volo

**O → Officina → Simula danni → Caso** mostra sei casi su ciascuno dei primi tre modelli. Osserva i pannelli alari, il timone, il carrello, l’elica e il cofano durante il distacco. I pezzi ruotano e cadono con inerzia, resistenza e vento. Le schegge decorative non generano danni secondari.

**C** mostra le condizioni del pilota e degli impianti. Una perdita d’olio può portare al grippaggio. Una semiala danneggiata può ancora sostenere parte del peso, con rollio asimmetrico e minore controllo. In carriera le ferite possono richiedere fino a sette giorni di cura. **La morte chiude il servizio del pilota**. Puoi consultare il diario e iscrivere un nuovo pilota.

**T → Planata** permette di allenarsi senza conseguenze sulla carriera. **H** cerca un corridoio d’emergenza e inserisce la guida. **M** mostra una stima del contatto. Le frecce restituiscono il comando manuale e **A** riattiva l’assistenza. Mantieni le ali livellate e richiama vicino al suolo. Usa **Q/E** per dirigere la corsa. La guida può sbagliare con vento, ostacoli o danni importanti. Un atterraggio fuori campo può salvare il pilota anche se la missione fallisce.

## La battaglia a terra

**N → Piave 1917 → Sud · San Donà → Usa piano → In volo** apre la rotta di circa 29 km con rilievi a Zenson, Fossalta e San Donà. Con **M** la carta mostra rotta e stato delle unità del settore più vicino. Le squadre possono avanzare, sparare, mettersi al riparo o ripiegare. Il conteggio degli effettivi è collettivo. In carriera i danni e le disponibilità di uomini e munizioni si trasferiscono alla sortita successiva con il recupero dei giorni trascorsi.

**O → Officina** presenta alle tavole 14–18 due pezzi campali, due fanterie e il barcone. In volo il fumo della Flak evolve per quasi nove secondi. Il lampo e le scintille si esauriscono molto prima. Le particelle visibili non rappresentano singole schegge balistiche.

Il [bollettino italiano del 13 novembre 1917](https://www.gazzettaufficiale.it/eli/gu/1917/11/14/268/sg/pdf#page=10) riferisce l’uso di barconi a Zenson. I cannoni sono interpretazioni del [75/27 Mod. 1911](https://www.difesa.it/assets/allegati/66307/italiano.pdf) e del [Feldkanone M.5](https://it.wikipedia.org/wiki/B%C3%B6hler_8_cm_Vz._1905). Le postazioni e le consistenze sono ipotetiche. Le schede distinguono le informazioni storiche dai valori della simulazione.

## Il fronte e le rotte estese

- **G → Carta del settore** mostra lo stato della carriera, le scorte e le munizioni di cannoni e mitragliatrice. I carichi dei camion, i danni e i giorni trascorsi in officina modificano le risorse. Un attraversamento interrotto rallenta il rifornimento. Ogni sortita conclusa salva le conseguenze, anche se fallita.
- Dopo il secondo ordine apri **G → Priorità del rapporto**. Scegli il ponte, la batteria est o nessun intervento. L’artiglieria riceve la richiesta per la prossima sortita. Il meteo influenza la dispersione. Controlla poi la carta del settore. L’orologio avanza durante i voli e a giorni fra le sortite, resta fermo a gioco chiuso.
- **N → Carta foto → Scala** amplia la pianificazione di Selva. La carta misura 49,152 km per lato. Il limite operativo è ±23 km per asse. **M** passa alla carta estesa quando la rotta o il velivolo escono dal centro. Fuori dalla valle la densità di oggetti interattivi è inferiore.
- **N → Piave 1917 → Usa piano → In volo** avvia una ricognizione separata. Incontra il ricognitore alleato e osserva il traffico di rifornimento. Sorvola Fagarè e Zenson entro 180 m e a 80–320 m di quota. I rilievi sono automatici. Dopo il secondo rientra alla base. **A** guida il volo, **M** apre la carta, **R** dal menu mostra le tracce. Le conseguenze di questo scenario libero restano nel resoconto del volo, separate dalla carriera di Selva.

Per le operazioni del novembre 1917 si vedano [Ministero della Difesa](https://www.difesa.it/assets/allegati/26625/montello_fagare.pdf#page=38) e [Treccani](https://www.treccani.it/enciclopedia/battaglie-del-piave_%28Dizionario-di-Storia%29/). Nove località sono orientate secondo coordinate geografiche moderne. Alveo, coltivazioni, strade, edifici, pista, reparti e missione sono ricostruzioni schematiche. Il terreno è planimetrico.

## Sala operazioni

- **E** apre l’enciclopedia con 87 schede consultabili in italiano e inglese. Cerca per titolo. Il pulsante Modello 3D apre l’Officina. I due manuali di 87 pagine sono in [italiano](output/pdf/Ali-di-Rame-IT.pdf) e [inglese](output/pdf/Ali-di-Rame-EN.pdf). I comandi e i messaggi di volo restano in italiano.
- **R** mostra il profilo attivo, le ultime 60 sortite concluse, le classifiche locali e le decorazioni. Scegli un volo e scorri il grafico per leggere i campioni. Ogni curva ha una scala propria. La rotta misura la distanza orizzontale. Il contatore dei colpi ricevuti comprende gli eventi di danno al velivolo. Esporta la traccia CSV o lo storico JSON. Per ripristinare l’intero profilo usa Esporta e Importa del diario. La scuola e i voli annullati non producono tracce.
- **N** apre l’editor. Configura i sedici campi, con quelli pertinenti all’ordine attivi. Genera dal seme ricostruisce il piano di partenza. Esporta JSON conserva anche le modifiche. I voli personalizzati non assegnano record, gradi o vittorie confermate. La traccia riporta comunque l’esito e il seme.
- **X** avvia subito un ordine procedurale in volo. Il seme controlla il piano, non garantisce una registrazione identica della partita.

### Scorta al dirigibile

In Editor seleziona **Il corriere**, poi **Scorta → Dirigibile italiano**. Proteggi l’aeronave lungo il passaggio offensivo. Rimani entro 1.250 m e lascia libero il suo asse di volo. C mostra separatamente prua, poppa, motore e stato dello sgancio. La missione è uno scenario immaginario a quota compressa. Il dirigibile è alleato e pilotato dall’IA. Il pallone frenato, invece, osserva per le batterie. La perdita del collegamento peggiora il tiro e la perdita di gas abbassa la quota.

### Carriera e albo

Il pilota comincia come aspirante. Dopo due, quattro e sei ordini riusciti diviene sottotenente, tenente e capitano. I nastri di gioco premiano primo, terzo e sesto ordine. Una sortita completa di carriera riuscita con almeno il 90% di integrità conferisce il distintivo di precisione. Cinque vittorie aeree confermate in voli ordinari o di carriera riusciti conferiscono il distintivo di asso. Le graduatorie confrontano profili locali per vittorie e punti. La graduatoria rivale usa i voli ordinari nella finestra delle ultime 60 registrazioni e le uscite di carriera. Le vecchie carriere recuperano i dati del registro, senza dedurre tracce o vittorie di voli liberi precedenti.

## La carriera nella valle di Selva

Scegli **Diario** o premi **G**. Il primo profilo è già pronto. Con **+ Pilota** puoi aprire una nuova carriera. Il menu a tendina permette di passare tra i piloti. I record dei voli liberi rimangono separati.

La campagna inizia il 24 settembre 1917. Sei ordini collegano la ricognizione del ponte, la colonna, la scorta, il pallone, il duello e il campo avanzato. La carta indica la zona iniziale di ciascun incarico. Il meteo è assegnato dall’ordine. Il pulsante in basso a destra accanto a **In volo** alterna la partenza rapida alla sortita completa. A attiva l'assistente e Spazio esegue l’azione richiesta.

Ogni sortita conclusa compare nel registro. Premi una riga per rileggerne i dettagli. Se l'ordine fallisce, riprovalo. Il ritorno al diario dalla pausa o la chiusura del browser durante il volo annullano il tentativo in corso. Non è previsto il ripristino a metà missione.

| Esito | Punti |
|---|---:|
| Obiettivo mancato | −5 |
| Obiettivo raggiunto ma rientro fallito | 0 |
| Obiettivo e rientro riusciti | 20 |
| Bonus per sortita completa riuscita | +5 |
| Bonus per rientro riuscito con almeno l’80% di integrità | +5 |

Ogni sortita fa avanzare il calendario di un giorno. Le riparazioni ne aggiungono uno sotto l’80% di integrità o due sotto il 50%. Alla ripartenza il velivolo è riparato. Il registro conta come vittorie aeree solo i caccia abbattuti dal giocatore durante la scorta e il duello conclusi con successo. Le tre menzioni dopo il secondo, quarto e sesto ordine sono riconoscimenti narrativi immaginari.

Apri **Carta del settore** nel diario per leggere la situazione alla data successiva. Le lettere A–C individuano le difese, D–F gli hangar e G il punto di ormeggio del pallone. Una croce indica un relitto. I conteggi in basso coprono tutta la valle. Esc o Diario richiude la carta.

Ogni pilota conserva le conseguenze delle sortite concluse, anche fallite. Le postazioni distrutte restano fuori uso per quattro giorni e gli hangar per sette, contando il tempo già trascorso al rientro. Gli impianti danneggiati recuperano dieci punti al giorno, quattro se le scorte scendono sotto 25. Sono tempi scelti per il gioco. Fumo e incendi si spengono tra i voli. Restano gli alberi caduti, le ultime 32 tracce leggere e le ultime 32 tracce maggiori, inclusi i relitti. Il reparto sostituisce un pallone abbattuto se l’ordine richiede di colpirlo. Autocarri e velivoli ripartono ogni volta. Nei vecchi diari privi di dati sul terreno, le strutture iniziano integre e l’ordine del pallone già completato determina la sua assenza.

**Esporta** salva il profilo selezionato come file JSON. **Importa** crea una copia senza sostituire i piloti esistenti. Il salvataggio automatico dipende dalla memoria locale del browser, che può cambiare spostando il file HTML. Esporta il diario prima di cambiare cartella o dispositivo. Se il salvataggio è disabilitato o un’altra scheda ha modificato i dati, il gioco mostra un avviso e permette di esportare il profilo.

## Piloti e pattuglie

Dal menu premi **B** o scegli **Piloti**. La pattuglia rivale comprende sei piloti immaginari. Selezionane uno per Il corriere o Duello sul fiume in volo libero. In carriera la squadriglia tiene conto delle uscite precedenti, aggiorna l’esperienza e rimpiazza gli abbattuti. Le riserve, quando necessarie, usano un profilo semplificato. Nella sezione Assi storici trovi dodici schede con fonti consultabili online. I testi si leggono anche senza rete.

Se attivi i dati degli avversari in Y, con **C** in volo puoi esaminare le decisioni dei rivali, le sortite, i colpi rimasti e il carburante. È un aiuto moderno per capire la simulazione. Un gregario poco esperto rimasto solo può disimpegnarsi. Anche i danni e la scarsità di risorse possono indurre il rientro. Un avversario che lascia il combattimento non vale una vittoria aerea. L’esito appare nel rapporto. Anche le postazioni e l’osservatore hanno munizioni limitate.

### Assi in missione

In **Y → Avversari e danni → Assi in missione** scegli **Mai**, **Occasionali** oppure **Quando compatibili**. Il profilo standard riserva il 12% delle selezioni idonee agli assi. È una scelta di gioco. Visibilità, percorso e condotta determinano il contatto. Il rapporto finale identifica gli assi che hanno acquisito il contatto. Il saluto iniziale è riservato ai duelli. I rombi restano disattivati di serie.

- **Volo libero e Comando**. Scegli Il corriere, Duello sul fiume o una pattuglia. Le missioni senza data della valle simulano il tardo novembre. Una scelta esplicita di avversario nel menu B ha priorità in volo libero. I piani ordinari dell’editor conservano il capopattuglia impostato.
- **Carriera**. Negli ordini di scorta e caccia Brumowski è disponibile dall’inizio, Linke-Crawford da ottobre, Kiss e Arigi dal 15 novembre. La finestra termina il 30 novembre. Queste date delimitano l’impiego nel gioco. Un asso abbattuto in carriera non rientra in quella campagna. Le statistiche dei sei personaggi di fantasia e l’albo dei duelli restano separati.
- **Piave**. Nelle ricognizioni dell’editor la Flik 41J può sorvegliare il primo rilievo. Con **Quando compatibili** il seme 1 genera una coppia e il seme 3 un solitario. L’obiettivo resta il rilievo.
- **Livree**. Il teschio di Brumowski e il falco di Linke-Crawford sono emblemi stilizzati sui fianchi. Il rosso per Brumowski è riservato a novembre e alle sfide. Colori e disegni di Kiss e Arigi sono approssimativi. Il volo in coppia o in copertura è una situazione simulata. I gradi sono resi in italiano.

Fonti aggiuntive per le schede e le livree includono le [fotografie raccolte da J. Herris](https://flyingmachines.ru/Site2/Arts/Art29083.htm), la [Mostra della Grande Guerra di Borgo Valsugana](https://www.mostradiborgo.it/storie/julius-arigi/), il [profilo modellistico di Kiss](https://roden.eu/en/kits/024), il [museo di Le Bourget](https://www.museeairespace.fr/aller-plus-haut/collections/spad-vii/) e il [documento dell’archivio austriaco su Banfield](https://wk1.staatsarchiv.at/luftkrieg/gottfried-baron-banfield/).

## Cedimenti e incendi

In Officina scegli l’aviorimessa o la casa e premi **Simula danni**. Le capriate cedono in successione, mentre la perdita di due pareti provoca il collasso della casa. In volo la nube di polvere accompagna l’impatto e i detriti si disperdono. Le schegge visive non infliggono danni secondari. I tempi e le resistenze sono parametri di gioco.

Un tracciante che danneggia gravemente un serbatoio può innescare un incendio. La pioggia ne riduce la durata. Nel gioco, ridurre il gas accelera lo spegnimento ma costa velocità. Il fuoco aggrava le perdite di carburante e danneggia il motore. Queste regole sono semplificazioni ludiche.

## Tiro e fronte terrestre

La Vickers dello SPAD, il tiro del caccia avversario, la postazione mobile dell’osservatore e la mitragliatrice di terra hanno profili distinti. I proiettili ereditano il moto del tiratore e risentono della gravità e della resistenza dell’aria in presenza di vento. Un colpo ogni quattro lascia una scia visibile e ha una resistenza leggermente maggiore. È una scelta di leggibilità e bilanciamento. Il [quaderno di Harold Gordon Cornell del 1917](https://transcribe.awm.gov.au/transcription/item/awm201922242-10) menziona i traccianti. La proporzione nel nastro e le prestazioni simulate non sono ricostruzioni documentate del munizionamento italiano.

La prima intersezione con un volume valido ferma il colpo. La compartimentazione del velivolo distingue semiali, motore, coda, serbatoio, radiatore, pilota, carrello, elica e circuito dell’olio. I colpi ordinari e traccianti non simulano penetrazione o rimbalzo. Il fuoco amico è limitato. Le schegge della flak e gli urti conservano una ripartizione semplificata dei danni.

Le batterie campali sul terreno producono salve anche lontano dal pilota. Gli impatti possono segnare il terreno, spezzare alberi e danneggiare edifici e mezzi. I pezzi dipendono dalle munizioni, dalle condizioni della squadra e dai danni subiti. I danni ai muri persistono in carriera. I relitti degli autocarri distrutti fuori dal ponte vengono spostati sul ciglio della strada fra due sortite, nei limiti del numero di tracce conservate. La colonna del giorno successivo riceve mezzi nuovi. Assale, cabina e motore influiscono sulla marcia. I danni al cassone deformano il carico e la copertura.

## Officina

Scegli **Simula danni** su uno dei cinquanta modelli e premi **Ripristina** per confrontare la struttura integra. Le anteprime non modificano il diario.

Dal menu premi **O** oppure scegli **Officina**. Trovi cinquanta modelli, comprese le varianti con cassone aperto e centinato. La rotazione parte da sola. Trascina il modello per osservarlo da un'altra angolazione. Con la rotella o i pulsanti − e + puoi avvicinarti ai particolari. Le frecce orizzontali cambiano modello, quelle verticali regolano l'ingrandimento. Spazio ferma o riavvia la rotazione. Esc torna al menu.

I mezzi esposti sono gli stessi della simulazione in assetto integro. La galleria permette di esaminarli a distanza ravvicinata. In missione la quantità di dettagli dipende dalla dimensione sullo schermo. Le sagome, le livree e i colori sono interpretazioni artistiche.

## Scuola e sortita completa

Dal menu premi **T** o scegli **Scuola**. Puoi provare decollo e atterraggio separatamente senza incidere sui record. **A** inserisce o disinserisce l’assistenza. Una correzione manuale ai comandi di volo disinserisce l’assistenza.

Prima di avviare una delle sei missioni, premi **F** o il pulsante **Partenza · in volo** per attivare **Sortita completa**. La scelta vale finché non la cambi o ricarichi il gioco. Partenza rapida e completa condividono il record della stessa missione.

1. **Partenza.** Tieni W o + fino a piena potenza. Usa Q ed E per la direzione. All’avviso di rotazione tieni premuta ↓ per sollevare il muso. Su touch usa ▲. La scuola termina a 45 m. Nella sortita completa sali a 145 m per entrare nella fase operativa.
2. **Rientro.** Dopo l’obiettivo l’assistenza si attiva e dirige il velivolo a sud del campo. In manuale portati ad almeno 800 m a sud del centro, entro 285 m dall’asse, e vira a nord. L’indicazione FINALE conferma l’ingresso nel circuito di avvicinamento.
3. **Finale.** Punta a circa 110 km/h. Il rettangolo sul terreno indica il riferimento di contatto. Nel riquadro SENTIERO il cursore alto indica che sei sopra la traiettoria ideale. Correggi con movimenti brevi. Compensa il vento da ovest. Tieni le ali livellate e richiama sotto i 5 m riducendo il gas.
4. **Contatto e arresto.** Tieni il velivolo sulla striscia fino all’arresto. Un contatto duro può costare otto punti di integrità. Sul rapporto trovi velocità, discesa, scarto laterale e corsa a terra. Per riattaccare in manuale durante una sortita completa dai pieno gas e cabra prima del contatto, con almeno 2 m di margine sopra la quota delle ruote.

La striscia erbosa è larga 70 m. I limiti di questa simulazione sono convenzioni di gioco. Durante la fase iniziale la formazione della missione viene attivata solo al termine della salita. In finale il simulatore aiuta a mantenere una discesa regolare e dopo il contatto riduce la manetta. Lo scorrimento sul terreno e il carrello sono semplificati.

## Il primo passaggio

Seleziona **Il ponte di Selva** e premi Invio. A attiva la guida assistita. Quando compare **OSSERVA**, premi Spazio o tocca AZIONE. Per confermare l'osservazione devi essere entro 320 m dal ponte a 80–320 m di quota con le ali quasi orizzontali. La guida di rientro si inserisce da sola. Per riprendere i comandi usa le frecce o intervieni sulla manetta.

| Comando | Funzione |
|---|---|
| 1–6 e Invio | Seleziona e avvia |
| ← e → | Inclina le ali e vira |
| ↓ e ↑ | Cabra e picchia |
| J e L, I e K | Guarda a sinistra e a destra, in alto e in basso |
| V | Torna a guardare avanti |
| Q ed E | Timone di direzione a sinistra e destra |
| W e S | Aumenta e riduci la manetta |
| Spazio | Conferma l'osservazione o spara |
| A | Attiva o disattiva la guida assistita |
| B | Dal menu apre i fascicoli dei piloti |
| C | Mostra danni e situazione della pattuglia rivale |
| M | Carta |
| Esc o P | Pausa |

Trascina sulla scena con mouse o dito per guardarti attorno. Doppio clic o **Centra** riporta lo sguardo avanti. Il mirino scompare guardando di lato. Il tiro resta allineato al muso.

Sul pannello tattile ▲ alza il muso e ▼ lo abbassa. Usa + e − per il motore. C e M lasciano scorrere il tempo. I record vengono salvati se il browser consente la memoria locale.

## Ordini

- **Il corriere** — Resta entro 1.250 m dal ricognitore fino al valico e respingi il caccia rosso.
- **Duello sul fiume** — Abbatti o costringi al rientro entrambi i caccia. Usa raffiche brevi sotto i 500 m.
- **Il campo avanzato** — Metti fuori uso i due aerei parcheggiati. Inizia a sparare a circa 300 m. Richiama in tempo per superare i capannoni. Se manchi il secondo aereo, allunga il passaggio prima di tornare sul campo.
- **Occhi sul fronte** — Interrompi l’osservazione dell’aerostato frenato. Il pallone scende se colpito a sufficienza. Evita la collisione e rientra.
- **La colonna** — Segui la strada che attraversa il ponte. Con A puoi delegare la rotta. Quando appare l'avviso tieni premuto Spazio o AZIONE per 2,4 secondi. Il binocolo 4× segue automaticamente la colonna e il volo continua. Rilascia per tornare alla visuale normale. Rientra con il rapporto prima di concludere la sortita.

Per osservare la colonna mantieni una quota di 55–230 m con inclinazione inferiore a circa 33°. Il limite di distanza varia da 390 m con tempo asciutto a 320 m nella pioggia più intensa. La mappa e il rapporto danni interrompono l’osservazione. Se perdi il primo passaggio puoi riprovare finché la colonna non esce dal settore. Il binocolo è disponibile nella sesta missione, dove sostituisce il comando di fuoco.

Nella modalità rapida, per concludere il rientro manuale passa entro 170 m dalla base, sotto 100 m di quota e 150 km/h, con le ali quasi pari. Si parte già in volo e si termina in avvicinamento.

## Meteo e difese

Prima della partenza premi **Variabile** per alternare il passaggio di un fronte, il sereno e la pioggia. Il vento sposta gli aerei e il fumo. Le raffiche disturbano il volo, la foschia riduce la visibilità e la copertura influenza l’avvistamento. La carta M indica AA per le batterie e OBS per il pallone. C riporta vento e stato dei comandi.

La contraerea produce scoppi ritardati con fumo scuro, scosse e possibili danni da schegge. A bassa quota si aggiungono le raffiche traccianti. Le postazioni possono essere messe fuori uso nelle missioni armate. L’osservatore del corriere ha un’arma difensiva posteriore. La barra sotto il contatore dei colpi indica il calore della tua mitragliatrice. Il fuoco continuo la blocca temporaneamente. Rilascia Spazio e attendi il raffreddamento.

## Pilotaggio e danni

Una virata stretta aumenta la portanza richiesta. Se l'aereo stalla, allenta la virata, abbassa il muso e dai gas. L'assistenza alleggerisce i comandi in stallo. Le ali danneggiate riducono la superficie utile e causano rollio asimmetrico. I danni ai cavi possono limitare un solo verso di una manovra. Il rapporto distingue le sei direzioni. Una coda lesionata rallenta la risposta in beccheggio. Il motore può perdere potenza, il serbatoio perdere carburante e il radiatore provocare un surriscaldamento progressivo. Riduci la manetta se compare l'avviso dell'acqua.

In volo libero i danni durano una sortita. Gli hangar del campo avversario possono incendiarsi e cedere, lasciando ostacoli più bassi. Gli alberi possono spezzarsi in un urto. Le case conservano il danno su quattro pareti. Dopo il cedimento di due pareti il tetto crolla e il volume di collisione si abbassa. Gli aerei abbattuti lasciano relitti e tracce a terra.

## Criteri storici e limiti

Il caccia iniziale è lo SPAD VII. Per dimensioni, massa a pieno carico di 705 kg e presenza italiana dal marzo 1917 si veda la [scheda dell'Aeronautica Militare](https://www.aeronautica.difesa.it/2023/10/04/spadvii/). Il motore Hispano-Suiza e la singola Vickers sono documentati anche dal [National Museum of the USAF](https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/197407/spad-vii/). Il [Museo Baracca](https://www.museobaracca.it/il-museo-2/) conserva un esemplare italiano.

La valle, le sortite e i reparti sono immaginari. Il cruscotto è interpretato, con indicazioni moderne per facilitare il volo. Il traffico aereo combina tipi generici e varianti ispirate a modelli documentati. La scena usa 480×270 pixel e 256 colori, con modelli poligonali e sprite procedurali. Il menu e i comandi HTML sono separati dalla tavolozza.

La dinamica usa un modello semplificato di virata coordinata, densità, resistenza, spinta e stallo. I coefficienti, la precisione del tiro, i guasti e il numero di colpi sono tarati per il gioco. La mira assistita corregge la direzione alla partenza entro una tolleranza più ampia con la guida automatica. Il colpo prosegue poi senza inseguire il bersaglio. Gli altri piloti usano una dinamica semplificata. Mancano ancora una validazione su prove di volo storiche e un modello delle sospensioni del carrello. La campagna è una sequenza narrativa fissa.


Per il ruolo degli aerostati si veda [Air Warfare, 1914–1918 Online](https://encyclopedia.1914-1918-online.net/wp-content/uploads/2023/01/ams/959264/pdf/1914-1918-Online-air_warfare-2018-08-24.pdf#page=2). Gli [atti della Difesa sul 1916](https://www.difesa.it/assets/allegati/43042/atti_2016_1916_evoluzione_geopolitica_conflitto.pdf#page=279) documentano palloni e postazioni nel contesto italiano. Sono riferimenti generali. Non dimostrano lo schieramento delle batterie in questa valle inventata.

I cannoni contraerei e le mitragliatrici a terra sono categorie generiche. Ogni scoppio consuma un colpo e può danneggiare ciascun velivolo vicino una sola volta nella fase iniziale di 0,09 s. Il raggio è di 19 m al centro e 14 m per gli scoppi laterali. Direzione e distanza determinano quali parti colpire e con quale intensità. Il fumo residuo è innocuo. Le nuvole sono disegnate a strati. Vento, raffiche e fronte meteorologico sono funzioni di gioco a tempo compresso. La temperatura dell’arma è un indicatore convenzionale. Il gioco non ricostruisce tutti i mezzi, i materiali e gli armamenti del conflitto.


## Autocarri e ponte

La colonna percorre la strada verso est. I mezzi rallentano con la pioggia. Nelle sortite armate possono subire danni e fermarsi, costringendo quelli dietro ad arrestarsi. La colonna riparte da condizioni iniziali a ogni sortita. Il ponte ha cinque campate. Nella missione dell’aerostato, avvicinandoti al ponte ancora integro, vedrai due colpi di artiglieria nel fiume e il cedimento della campata centrale. Anche un aereo abbattuto che precipita sul ponte può aprire un varco. Gli autocarri in arrivo frenano, quelli sulla campata ceduta cadono e quelli oltre il varco proseguono. Il fuoco della mitragliatrice non abbatte il ponte.

In carriera ogni campata richiede sei giorni di lavori, compreso il tempo trascorso fra due voli. La carta del settore indica i varchi in rosso e i giorni fino alla riapertura. Per vedere il cedimento senza modificare la carriera, apri Officina con O, premi sette volte ← dalla prima scheda e scegli **Simula danni**. Puoi ruotare il modello e ripristinarlo.

Gli autocarri sono interpretazioni generiche di mezzi con cassone aperto o centinato. La [Rivista Militare dell'Esercito](https://www.esercito.difesa.it/comunicazione/editoria/Rivista-Militare/archivio/Documents/2002/Rivista%20Militare%202002%20-%20Numero%203.pdf#page=92) documenta l'impiego di autocarri nella Grande Guerra. L'itinerario, la composizione della colonna e la funzione di inseguimento ottico sono scelte di gioco.


## Carta fotografica di Selva

Con **N → Carta foto** prepari una variante della ricognizione del ponte. Premi **Esempio** per provare tre passaggi a ovest del fiume. Puoi anche toccare la carta, spostare i punti trascinandoli e riordinarli con le frecce. **Applica** trasferisce il percorso all’editor. Salva il piano con **Esporta JSON** prima di cambiare ordine o rigenerare dal seme. Senza punti si vola direttamente al ponte.

In volo **A** guida verso il primo punto ancora da coprire. **M** mostra i riferimenti numerati. Il rilievo si registra automaticamente entro 180 m in orizzontale, a quota 80–320 m. Puoi anticipare i passaggi o coprire più cerchi insieme. Dopo l’ultimo avvicinati al ponte entro 320 m nella stessa fascia di quota, livella le ali e premi **Spazio**. La guida non tiene conto della fattibilità di tutte le rotte disegnate.

Con **R → Carta** scorri i campioni della sortita. La traccia azzurra mostra il volo, la linea tratteggiata il piano di ricognizione. Per le nuove sortite personalizzate **Modifica piano** recupera i parametri salvati nel profilo.
