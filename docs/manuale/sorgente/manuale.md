# Per cominciare

**Ali di Rame** è un simulatore di volo sul fronte italiano, dal novembre 1917 al novembre 1918. Si volano trenta aerei, da soli o in pattuglia, dentro una guerra che va avanti anche quando non ci siete.

Ogni aereo è fatto di pezzi. Lo stesso pezzo pesa, porta, si colpisce, brucia e si stacca. Per questo un danno non toglie punti: cambia il modo in cui l'aereo vola.

## Che cosa serve

| Sistema | File | Come si avvia |
|---|---|---|
| Windows 10 (1903 o dopo) e 11, 64 bit | `ali-di-rame-…-windows-x86_64.zip` | estraete tutta la cartella, aprite `ali-di-rame.exe` |
| Debian 13 e derivate, amd64 | `ali-di-rame_…_amd64.deb` | `sudo apt install ./ali-di-rame_…_amd64.deb`, poi dal menu Giochi |
| Altri Linux, x86-64 | `ali-di-rame-…-linux-x86_64.tar.gz` | estraete tutto, avviate `./ali-di-rame` |

Bastano tastiera e mouse; un joystick aiuta. La rete non serve mai. Il programma per Windows non ha una firma digitale: la prima volta può comparire l'avviso di SmartScreen.

## Il primo volo, in cinque minuti

Il gioco si apre sulla pagina del titolo. In fondo al foglio c'è il **grado**: con le frecce di lato scegliete *allievo* o *pilota*, se è la prima volta. Poi avete due strade: **La scuola di volo**, che è la più comoda, o subito **Un ordine di volo**. Qui sotto la seconda.

![La pagina del titolo](titolo.png)

1. Aprite **Un ordine di volo**. Con le frecce scegliete **Hanriot HD.1**, compito **Caccia al ricognitore**, *si incontrano*: **novellini**. Le frecce di lato cambiano la voce.
2. Premete `Invio`. Siete seduti nell'aereo, sul prato, a motore spento.
3. Premete `I`: gli avieri lanciano l'elica. Aspettate che il motore si scaldi, poi di nuovo `I` per far togliere i tacchi.
4. Tenete `W` finché la manetta è tutta avanti. L'aereo corre: correggete con `A` e `D`, piccoli colpi di piede.
5. Quando la coda si alza e i comandi rispondono, tirate appena con la **freccia giù**. L'aereo si stacca da sé.
6. Salite piano. `J` apre la carta sul ginocchio: la rotta è a matita.
7. Per abbreviare il viaggio premete il **punto**; la **virgola** rallenta. Se compare un nemico, il tempo torna vero da solo.
8. Per tornare, `L`: il pilota automatico riporta al campo e atterra.

> Se non sapete che cosa fare, premete `P`: l'automatico prende i comandi e porta avanti l'ordine da solo. Guardarlo è un buon modo per imparare. `P` di nuovo, e tocca a voi.

![La scrivania: la carta, l'aereo scelto, l'ordine da compilare](ordini.png)

# La scuola e i gradi

Dieci lezioni, dal rullaggio al brevetto, con l'aereo che volete. Sulla lavagna c'è la manovra; in volo un foglietto in alto a sinistra dice che cosa fare, quanto manca e dov'è la prossima bandierina.

![Il registro della scuola, e una lezione](scuola.png,scuola_rullaggio.png)

| | Lezioni |
|---|---|
| Allievo | rullare, staccarsi da terra, virare, posarsi accanto alla T, posarsi a motore spento |
| Perfezionamento | stallo e vite, capriole, dietro al capo, tiro alla sagoma |
| Esame | il brevetto: su a 1.200 metri, una spirale, un otto, e giù alla T. Si apre passate le prime cinque |

- Il voto è in trentesimi e si passa con diciotto. La pagella dice che cosa è costato dei punti.
- `P` in volo: l'istruttore prende i comandi e fa vedere. Quel volo non prende voto; `R` lo ricomincia.
- Le capriole sono solo per i caccia. Il Caproni non fa nemmeno stallo e tiro.

![La pagella](scuola_pagella.png)

## I gradi di difficoltà

Il grado si cambia dal titolo o da `F10`, foglio *Gioco*, e vale dal volo dopo. Cambia chi avete di fronte e quanto siete aiutati. **Aria, motore, legno e pallottole sono gli stessi per tutti.**

| | Allievo | Pilota | Guerra vera | Senza sconti |
|---|---|---|---|---|
| Bravura dei nemici | 45 % | 75 % | 100 % | 125 % |
| Mira della contraerea | 35 % | 70 % | 100 % | 125 % |
| Chi vi tiene la mano | l'istruttore: ali in piano, niente stallo | il piede da solo | nessuno | nessuno |
| Segni in aria | nomi, distanze e dove sparare | nomi e distanze | nessuno | nessuno |
| Le armi si inceppano | no | sì | sì | sì |
| I nastri finiscono | no | sì | sì | sì |

Le sei voci si cambiano anche una per una: il grado diventa *a modo vostro*. Di serie è *guerra vera*.

# La scrivania

L'ordine di volo è un modulo. Su e giù scelgono la riga, sinistra e destra la cambiano, `Invio` parte. `Pag↑` e `Pag↓` spostano di un mese.

| Voce | Che cosa decide |
|---|---|
| Aereo | con lui cambiano il campo, il reparto e i compiti possibili |
| Compito | quindici in tutto; vedi il capitolo 9 |
| Giorno, ora | che aerei ci sono al fronte, dove passa la linea, luce, luna, stelle |
| Tempo | un tempo a scelta, o quello che fece davvero quel giorno |
| Si incontrano | nessuno, novellini, piloti esperti, assi |
| Partenza | dal campo a motore spento, o già in volo |
| Bombe | quali e quante, per chi ne porta |
| Dove | il posto, fra quelli buoni per quel compito |

Le note sotto il modulo spiegano il compito. Se una frase in rosso dice che lo chiede il comando, il bersaglio cerchiato conta anche per altri: vedi il capitolo 13.

## Dove portano gli altri tasti

| Tasto | Pagina |
|---|---|
| `F1` | l'enciclopedia: 153 voci, con figure girate dal motore del gioco e fotografie d'archivio |
| `F2` | joystick e gamepad |
| `F3` | i duelli storici e la sfida libera |
| `F4` | l'albo: piloti, reparti, classifica, cronaca, bollettini, comandi |
| `F5` | la carriera |
| `F6` | il foglio di carico |
| `F7` | le missioni scritte e l'editor |
| `F8` | la scuola di volo |
| `Esc` | la pagina del titolo |
| `F10` | impostazioni e mod |
| `F11` | schermo intero |
| `G` | il volo libero, per provare e per rompere le cose |

## Il foglio di carico

`F6` mostra che cosa si mette a bordo: benzina, nastri, tipo di cartucce, bombe, razzi, peso di chi pilota. Accanto si legge subito che cosa ne viene: corsa di decollo, salita, tangenza, minuti di benzina, carico di rottura, e dove cade il baricentro. Sull'SP.3 si sceglie anche il secondo treppiede, sul Nieuport 27 una seconda mitragliatrice. `R` rimette il carico di regola.

![Il foglio di carico, coi razzi Le Prieur sullo SPAD VII](carico_razzi.png)

# Volare

## I comandi

| Tasto | Effetto |
|---|---|
| frecce | la barra: giù tira e il muso sale, su spinge, di lato inclina |
| `A` `D` | la pedaliera |
| `W` `S` | la manetta |
| `Spazio` | fuoco |
| `O` | sgancia una bomba, o dà contatto ai razzi |
| `I` | contatto; poi via i tacchi |
| `K` | toglie il contatto |
| `V` | cambia vista |
| `J` | la carta sul ginocchio |
| `L`, `P` | si torna a casa; pilota automatico |

L'elenco completo è nel capitolo 18. Tutti i tasti si riassegnano con `F10`.

## Guardarsi attorno

Il mouse gira la testa, fino a sbirciare la coda sopra la spalla. Il tasto destro la riporta davanti. Da tastiera ci sono `Q` `E` per i lati, `X` dietro, `Z` in alto e `Maiusc` per gli strumenti. Chi abbatte qualcuno, di solito, l'ha visto per primo.

![SPAD XIII: di fianco, e sopra la spalla](sguardo_fianco.png,sguardo_dietro.png)

## Decollare

I motori freddi non tirano: date loro qualche decina di secondi al minimo. Si decolla controvento, col gas tutto avanti. Il motore trascina il muso da una parte e il piede lo corregge; sullo SPAD XIII l'elica gira al contrario, e ci vuole l'altro piede. Non strappate l'aereo da terra: lasciategli prendere velocità.

## In crociera

- **Virare** è barra di lato, un poco di piede dalla stessa parte, un poco di barra indietro. Più ci si inclina, più velocità si perde.
- **I motori rotativi** (Hanriot, Camel, Nieuport) hanno il motore che gira con l'elica. Per questo virano meglio a destra, e il muso si sposta quando si gira in fretta.
- **I motori ad acqua** si raffreddano in discesa e si scaldano in salita. Tenete d'occhio il termometro.
- **Con le nuvole** perdete l'orizzonte. Guardate velocità, bussola e livella, e non fidatevi della schiena.

## Lo stallo e la vite

Se l'aereo rallenta troppo le ali smettono di portare. Se in quel momento il muso scivola di lato, comincia a girare scendendo. Per uscirne:

1. togliete gas;
2. piede a fondo dalla parte **contraria** a quella in cui girate;
3. barra avanti, poco oltre il centro;
4. appena smette di girare, piede al centro e richiamate piano.

Tirare la barra è quello che viene naturale, e peggiora le cose. Servono alcune centinaia di metri.

## Fra i monti

A nord della pianura la terra sale davvero: il Montello, il Grappa, l'Altopiano, la Valsugana.

- **L'altimetro conta dalla pianura.** Sull'Altopiano può segnare mille metri con cento metri d'aria sotto le ruote. Guardate fuori.
- **Salite prima, non davanti alla parete.** Un caccia fa quattro o cinque metri al secondo: per mille metri gli servono più di dieci chilometri.
- **In una valle state da un lato**, così la virata ha tutto lo spazio. Se la testata è chiusa e non ci passate, girate subito.
- **Un campo in fondo a una valle si attacca girando stretto**: scendete vicino al bersaglio, non largo contro le pareti.
- **Una cresta nasconde.** Chi ci passa dietro non lo vedono né i caccia né i cannoni.
- **Senza motore** cercate il fondovalle: sui pendii non ci si ferma.

## Atterrare

Guardate la manica a vento e il telo bianco a T: si arriva sempre controvento, bassi, col motore al minimo. A un metro dal prato tirate piano la barra, finché l'aereo non vuole più volare, e tenetela indietro mentre rulla. Di notte `F5` accende i fari del Brandenburg.

**Col vento di fianco**, su un biposto, non tirate subito. Posate le ruote e tenete la coda alta finché l'ala porta, dritti a colpi di piede; poi la barra indietro. A coda bassa troppo presto un soffio basta a far toccare la punta di un'ala.

> Meglio arrivare un poco alti che un poco bassi. Se siete alti si può scivolare d'ala, barra da una parte e piede dall'altra. Se siete bassi col motore fermo, non c'è rimedio.

# Dentro la cabina

Gli strumenti si leggono come allora: ogni lancetta mostra quello che succede davvero a quell'aereo. Non tutti hanno gli stessi, e uno strumento colpito smette di dire la verità. `Maiusc` abbassa lo sguardo, `U` accende la lampada di notte.

| Strumento | Che cosa dice |
|---|---|
| Contagiri | se il motore rende, e se in picchiata lo state tirando troppo |
| Anemometro | la velocità nell'aria, non sul terreno |
| Altimetro | la quota; sugli aerei italiani la lancetta gira a rovescio |
| Termometro dell'acqua | se il radiatore basta; sugli SPAD si regolano le persiane con `F6` e `F7` |
| Pressione di olio e benzina | se qualcosa perde, qui si vede per prima cosa |
| Bussola | la rotta; in virata balla |

I numeri scritti sullo schermo, come la velocità e la quota, si accendono con `N`. Quando i fili fra le ali passano dal canto all'urlo, state andando troppo forte.

![Gli abitacoli dell'Albatros e del Brandenburg](cabina_albatros.png,cabina_brandenburg.png)

# Combattere

## Sparare poco, da vicino

In un decimo di secondo una pallottola fa settanta metri e un aereo cinque. Chi spara da lontano deve indovinare dove sarà l'altro. Avvicinatevi sotto i cento metri, mirate **davanti** a chi vi passa di fianco, tirate raffiche di due secondi. La canna si scalda e la rosa si allarga.

Non mirate all'aereo, ma a qualcosa dell'aereo: motore, pilota, serbatoio. Trenta buchi nella tela di un'ala non fermano nessuno.

## Le armi

- **La palla ordinaria** non si vede. La **tracciante** di giorno è un filo di fumo, di notte una striscia di fuoco.
- **La perforante** passa il ferro: buca un motore, o la caldaia di una locomotiva.
- **L'incendiaria** serve per i palloni.
- **Se l'arma si inceppa**, tenete premuto il fuoco: la mano va sulla manovella e di solito la libera. Sui Phönix le armi sono sotto il cofano e in volo non si raggiungono.
- **In picchiata** togliete gas prima di sparare: se l'elica gira troppo in fretta, il sincronizzatore può mandare un colpo in una pala.

![La vampa di notte, e la mano sulla manovella](armi_vampa_notte.png,armi_manovella.png)

## Scegliere come combattere

Nessun aereo è il migliore in tutto. L'Hanriot e il Camel cercano il cerchio stretto. L'Albatros e gli SPAD arrivano dall'alto, sparano una volta e se ne vanno. Chi accetta il combattimento preferito dell'altro, di solito lo perde.

Contro un biposto il posto giusto è **dietro e sotto**, dove l'osservatore non può sparare senza colpire la propria coda. Il Phönix C.I non ha deriva: lì bisogna restare proprio sotto.

Gli avversari hanno la stessa fisica e gli stessi comandi vostri, e vedono solo quello che vedrebbe un pilota. Un novellino spara da lontano e torna presto a casa. Chi ha esperienza arriva dal sole o da dietro una nube: guardatevi da quella parte. Le stesse nubi nascondono anche voi, ma uno straccio bucato no. Un asso aspetta col sole alle spalle.

## La contraerea

La batteria stima quota, velocità e rotta, e spara dove sareste fra qualche secondo. Cambiate qualcosa ogni dieci secondi: una virata dolce, cento metri di quota, un poco di gas. Chi fotografa non può farlo, ed è il motivo per cui la ricognizione era il mestiere peggiore. Sotto i duecento metri i cannoni non vi seguono, ma le mitragliatrici sì.

![Shrapnel e granate attorno a un ricognitore](contraerea.png)

# Quando qualcosa si rompe

In alto a sinistra si legge che cosa è successo, ma lo si capisce anche senza: l'aereo tira da una parte, trema, fuma.

| Che cosa | Che cosa succede | Che cosa fare |
|---|---|---|
| Tiranti e montanti | l'ala regge meno; una richiamata può strapparla | volate piano e diritto |
| Olio | sporca il parabrezza e gli occhiali; poi il motore si blocca | meno gas, e cercate un prato |
| Acqua | vapore, poi il motore scalda | meno gas, scendete, persiane aperte |
| Benzina | cola e può prendere fuoco | togliete contatto; sullo SPAD `F8` due volte butta il serbatoio principale |
| Pala d'elica | l'aereo trema tutto | motore al minimo, o spento |
| Fuoco | sale verso l'abitacolo | contatto chiuso, scivolate d'ala per tenere lontane le fiamme, a terra subito |
| Voi | un braccio ferito tira meno la barra; perdendo sangue si perde la vista | a casa, o al primo campo dei vostri |

## Uomini e bestie

Ogni corpo ha ossa, organi e vasi: conta dove passa il colpo. Chi ha un'arteria aperta ha pochi minuti, se nessuno gli stringe un laccio. A terra i compagni soccorrono, i portaferiti vengono con la barella, la colonna riparte coi vuoti nelle file. Un cavallo con una zampa spezzata non si rialza.

Quando colpite, in un angolo appare il bersaglio in trasparenza, con la strada del colpo e quello che ha toccato. `F9` accende e spegne la sezione; nel rapporto si rivedono tutte.

## Il fuoco e lo schianto

Quando brucia un serbatoio avete, di solito, meno di un minuto. La benzina tiene fredda la lamiera: un serbatoio pieno resiste, uno mezzo vuoto cede. Se era intero scoppia; se era già bucato si apre, e la benzina cola accesa. Circa una volta su quattro finisce con uno scoppio in aria. Vale per voi e per chi avete colpito.

Prima di toccare terra chiudete il contatto. L'incendio può arrivare subito, dopo dieci secondi o mai. L'angolo conta quanto la velocità: chi striscia di piatto quasi sempre si salva, chi arriva di muso quasi mai. In mezzo ci sono i feriti.

## A motore fermo

Prima di tutto abbassate il muso. Ogni cento metri di quota valgono sette o ottocento metri di pianura. Scegliete subito un campo dentro quella distanza e non cambiate idea. Il granoturco frena bene; un campo arato di traverso rovescia; la ghiaia del Piave sembra liscia e non lo è.

Senza una ruota, tenete su quell'ala finché c'è velocità. Senza carrello la pancia fa da freno. Senza alettoni si vira col piede, senza equilibratore si sale e si scende col gas.

**Il paracadute** c'è solo sull'UFAG e sul Phönix C.I: `Backspace` due volte. Gli altri, allora, non l'avevano.

![Tubo dell'olio reciso, e il fuoco al serbatoio](cabina_olio.png,fuoco_in_volo.png)

![Il serbatoio scoppia in volo, e i rottami dopo l'urto](scoppio.png,schianto.png)

# I trenta aerei

I numeri delle schede sono quelli da cui parte il gioco, e vengono dai suoi file di dati. Velocità e salita storiche hanno una fonte; molti limiti di rottura sono stime. I commenti in `data/aerei/` dicono quali.

@aereo nieuport11
Ottanta cavalli, un'ala e mezza, una Lewis sopra la testa. Nel 1917 era già vecchio.
**Finito il tamburo** il pilota ribalta l'arma e lo cambia a mano: volate diritto finché non ha finito.
In picchiata l'ala piccola vibra. Chi insiste la perde. Porta otto razzi contro i palloni.

@aereo nieuport27
Sale un po' meglio dell'Hanriot e gira stretto, ma in piano quasi tutti lo lasciano indietro. È l'aereo della 79ª fino all'armistizio.
**Combattete girando.** Se il nemico se ne va in velocità, lasciatelo andare.
Ha una Vickers sola. Nel foglio di carico si aggiunge una Lewis sopra l'ala: ventitré chili in più, due tamburi, e per cambiarli si vola diritto. Porta quattro razzi. In picchiata, come sul Nieuport 11, l'ala piccola vibra prima di cedere.

@aereo hanriot_hd1
Il caccia delle squadriglie italiane. Vira stretto, soprattutto a destra, e perdona molto.
Ha una mitragliatrice sola: avvicinatevi. In duello cercate il cerchio, mai la fuga.
**Da qui conviene cominciare.**

@aereo spad7
Non gira, picchia. Veloce e robusto, ma a motore spento plana come un sasso.
`F6` chiude e `F7` apre le persiane del radiatore; insistendo oltre il fondo tornano automatiche. Se brucia il serbatoio del ventre, `F8` due volte.
Da metà aprile 1918 ha il motore da 180 cavalli. Può portare sei razzi.

@aereo spad13
Il più veloce di tutti, con due Vickers. Ce l'hanno in pochi, nella 91ª.
L'elica gira al contrario di quella del VII: il decollo vuole l'altro piede.
**Se sentite urlare** si è rotto un dente del riduttore: a mezzo gas di solito si torna a casa, a tutto gas no.

@aereo sopwith_camel
Gira più stretto di ogni avversario, soprattutto a destra, dove però il muso cade. Tirato troppo va in vite.
La miscela va impoverita salendo: di solito ci pensa il pilota, con `F6` e `F7` la tenete voi.
Vola col 28 Squadron. Può portare quattro bombe da venti libbre.

@aereo albatros_d3_oef153
Due Schwarzlose e un motore che spinge. Arriva dall'alto, spara, risale.
L'ala bassa ha un longherone solo: in picchiata, se comincia a vibrare, togliete gas subito.
Nel cerchio stretto perde contro l'Hanriot.

@aereo aviatik_d1
Sale come pochi e gira bene, ma scalda.
**Fino a metà luglio 1918** una richiamata forte in velocità gli strappa le centine. Poi arrivano le ali rinforzate.
Dal primo luglio le armi sono a portata di mano, e si possono liberare.

@aereo phonix_d1
Non si rompe: esce intero da richiamate che strapperebbero altre ali.
È stabile e lento a rispondere: togliete barra in anticipo. Un'arma che si inceppa resta inceppata.

@aereo phonix_d2
Cinquanta chili meno del D.I, alettoni e coda nuovi: più svelto e più fragile.
**Fino a luglio 1918** il castello del motore geme quando si tira; fino a metà agosto si ripiegano le estremità dell'ala. Poi arrivano i rinforzi, e il motore da 230 cavalli.

@aereo saml_s2
Un biposto pesante e solido, lento a salire. Fotografa, dirige il tiro, bombarda, posa informatori.
L'osservatore ha una Revelli sull'anello, il pilota la sua sopra l'ala.

@aereo pomilio_pe
Grande e svelto: corre quasi come un caccia, sale bene, e spesso va senza scorta. Lo volano la 23ª e altre squadriglie dal febbraio 1918.
**Non strappate** in fondo a una picchiata: gli attacchi delle ali cedono.
A tutto gas può bruciarsi una valvola. Togliete gas e tornate. In finale plana a lungo: arrivate bassi.

@aereo sia7b
Corre e sale quanto il Pomilio, e porta quattro ore di benzina. Lo volano la 36ª dalla fine di novembre 1917, la 22ª, la 28ª e la 38ª, fino al 24 giugno 1918.
**Le ali si staccano tutte insieme** a chi strappa la barra oltre i 190 all'ora, e ogni aereo ha il suo limite. Virate dolci, richiamate lunghe: se vi attaccano, via diritto e spara l'osservatore.
Il cofano è alto quasi quanto gli occhi: in finale sporgetevi di lato. Può portare quattro bombe da quindici chili.

@aereo sp3
L'elica spinge, da dietro. Davanti a tutti siede l'osservatore, con la mitragliatrice: vede ogni cosa, tranne quello che arriva alle spalle. La 33ª lo vola dal primo giorno all'armistizio.
**Contro chi attacca da dietro** girate verso di lui, così l'osservatore può sparargli. Nel foglio di carico c'è il secondo treppiede: con quello spara anche all'indietro, ma solo in alto, sopra l'ala.
Va posato piano e con un po' di velocità in più: il carrello è la prima cosa che si rompe. Porta quattro bombe da dieci chili e due incendiarie, oppure quindici spezzoni.

@aereo re8
Il biposto degli inglesi. Lento, stabile, ostinato; il motore è ad aria e non ha acqua da perdere.
**Tenete velocità in finale**: sotto i cento all'ora cade. I serbatoi stanno contro il motore: prima di un atterraggio di fortuna chiudete il contatto.
La Lewis dell'osservatore gira tutto intorno: è la difesa vera. Può portare due bombe da 112 libbre.
Ha la corsa di decollo più lunga di tutti: **col prato fradicio si parte senza bombe**, e nei giorni peggiori non si parte.

@aereo bristol_f2b
Il biposto che attacca, al fronte dal 3 luglio 1918. **Volatelo come un caccia**: si punta il muso e si spara con la Vickers; se qualcuno vi arriva dietro, trova la Lewis dell'osservatore.
Va a caccia e di scorta, anche alla testa di una sezione, e fa il lavoro dei biposto: fotografie e bombe, dodici Cooper oppure due da 112 libbre.
È leggero di beccheggio e pigro di rollio. Le virate vogliono piede. Stalla intorno ai settanta all'ora, senza scherzi.
Tenete l'acqua sotto i novanta gradi con le persiane (`F6` chiude, `F7` apre), e muovetele per tempo. **Atterrate su tre punti e contro vento**: il carrello è stretto.

@aereo sva5
Un ricognitore con un uomo solo, più veloce di quasi tutti. Lo vola l'87ª da San Pelagio, dal 20 maggio 1918.
**Non duellate**: gira largo. Se un caccia vi viene addosso abbassate appena il muso, tutta manetta, e via diritto.
Pilota, fotografo e bombardiere siete voi. Le macchine scattano da sole quando le ali sono in piano. In finale plana a lungo: scendete sotto i cento all'ora.

@aereo albatros_d5
Il caccia delle tre squadriglie tedesche venute per Caporetto. Due mitragliatrici, mano pesante.
**In picchiata l'ala di sotto trema** dai 290 all'ora. È un avviso: rallentate. Oltre i 330 bastano pochi secondi e si stacca.
Si vola fino al 24 marzo 1918.

@aereo dfw_c5
Il biposto tedesco. Grande, docile, gira meglio di quanto sembri.
Ha un **freno ad artiglio** in mezzo alle ruote: motore al minimo, coda giù, barra al petto, e la corsa si dimezza.
La Parabellum dell'osservatore ha tamburi da 250 colpi. Si vola fino al 14 marzo 1918.

@aereo brandenburg_c1
Gli occhi dell'esercito austro-ungarico. Stabile, sale bene anche carico, si guida col volante.
La Schwarzlose dell'osservatore copre la coda.

@aereo ufag_c1
Il più svelto dei biposto. In salita il muso si impenna da solo: tenetelo giù.
Posatelo piano: la fusoliera soffre gli urti. Il cerchio dell'osservatore si allenta con gli strapazzi, e può strapparsi.
Ha i paracadute.

@aereo phonix_c1
Il contrario dell'UFAG: lento e fermo. Non ha deriva, e chi osserva spara quasi dappertutto.
Persa la gamba esterna dei montanti si torna a casa in volo piano, senza più richiamate. Ha i paracadute.

@aereo caproni_ca3
Tre motori, quattro uomini. Il timone va premuto prima del bisogno.
`Y` governa una manetta alla volta; `T` passa dal volante alla prua e alla poppa.
Con un motore fermo si torna a casa, più bassi. Se il pilota è ferito, il volante lo prende il secondo.

@aereo brandenburg_c1_notte
Vernice scura, scarichi senza fiamma, due fari sotto l'ala (`F5`), fino a 240 kg di bombe.
Vola soltanto al buio. Carico, sale adagio.

@aereo aeg_g4
Il bombardiere del gruppo 4 tedesco, dall'8 dicembre 1917 al 25 marzo 1918. Tre uomini e due motori; parte dalla Comina, **di notte**.
**In atterraggio il comando di quota è nervoso**: correzioni piccole e per tempo, il prato arriva a centoventi all'ora. I due fari stanno nel muso.
Con un motore fermo tenete **centoquindici all'ora**, piede dalla parte del motore buono e quell'ala appena bassa. Si scende adagio; chi rallenta per restare in quota si avvita. `Y` comanda una manetta alla volta.
Il mitragliere di poppa copre anche sotto la coda; a prua sta il comandante, che sgancia. Porta sei mine da 50 chili, oppure bombe più piccole o tre da 100.

@aereo voisin_sit
Il più lento di tutti, e l'unico fatto per non farsi sentire. Vola dal 15 maggio 1918, **di notte**, e porta di là informatori e piccioni.
**Il silenziatore**: `F6` lo inserisce, `F7` libera lo scarico; se non ci badate, ci bada il pilota. Salite a scarico libero e inseritelo oltre il fronte. Toglie forza e si arroventa: poco gas, o si sfonda.
Ha quattro ruote: posatelo piatto, con un po' di velocità in mano. L'informatore spinge giù la coda e lo volta. Spara solo in avanti: alle spalle non c'è difesa.

@aereo macchi_m5
Il caccia della Marina, dal 10 novembre 1917. Parte **dall'acqua**, a Sant'Andrea, nella laguna di Venezia; le due armi sono libere dall'elica.
**Decollo**: i marinai mettono in moto, e al secondo `I` mollano la cima. Tutto gas: lo scafo si alza e plana. Passati i novanta all'ora **tirate**, o resta attaccato all'acqua.
**Ammaraggio**: vento in faccia, muso appena alto, discesa dolce; toccata l'acqua tenete l'assetto e aspettate che si sieda. Chi arriva duro apre lo scafo: l'acqua entra, e troppa lo affonda.
Col motore fermo cercate **acqua**, non un prato: non ha ruote.

@aereo brandenburg_w18
L'idrocaccia austro-ungarico, a **Trieste** con Banfield. Uno scafo, due Schwarzlose ai lati del posto di pilotaggio, l'elica che spinge.
**Contro il Macchi** cedete dieci chilometri all'ora: cercate la quota e il cerchio, non l'inseguimento. Nessuno dei due vede dietro di sé.
Si parte e si ammara come col Macchi: tutto gas, il gradino, poi si tira. Non porta bombe.

@aereo lohner_l
Il vecchio idrovolante di **Parenzo**, per la caccia ai sommergibili. Chi pilota siede a sinistra, l'osservatore a destra con la mitragliatrice.
Va in volo a **cento** e si regge a **settantacinque**: virate larghe, mai più di trenta gradi, e il muso basso prima di tutto il resto.
**Decollo**: con la calma ci vogliono tre quarti di minuto e quasi ottocento metri. Lasciatelo correre sul gradino, e tirate **piano** dagli ottantacinque: uno strappo lo fa ricadere, e lo scafo si rompe.
Porta due bombe da 50 chili contro i sommergibili, oppure bombe più piccole.

@aereo gotha_g4
Il bimotore delle Flik di Aviano, da aprile al 23 settembre 1918. Tre uomini; si vola con la 103/G, dalla Comina, **di notte**.
Sale piano e vira largo. **Sganciate le bombe, la coda si fa pesante**: spingete il volante. Con un motore fermo la rotta si tiene, ma si scende: cercate un campo.
Il mitragliere di poppa spara anche **sotto la coda**, dalla galleria: venticinque gradi per parte, sessanta in basso. Di fianco ha le eliche.
Porta sei mine da 50 chili, oppure bombe più piccole.

# I compiti

| Compito | Che cosa si fa | Un consiglio |
|---|---|---|
| Caccia al ricognitore | trovarlo prima che finisca il suo lavoro | guardate dalla parte delle nuvolette della contraerea |
| Scorta a un ricognitore | riportarlo di qua con le lastre | state sopra e un poco dietro; non inseguite |
| Attacco a un pallone | incendiarlo | una passata sola, da vicino, con incendiarie o razzi |
| Mitragliamento di una colonna | fermarla | lungo la strada, mai di traverso; prima quello di testa |
| Incursione su un campo | colpire tende, hangar, aerei fermi | bassi e veloci, prima che si sveglino |
| Ricognizione fotografica | coprire una striscia di terreno | rotta, quota e ali in piano finché non è finita |
| Direzione del tiro | correggere una batteria | restate fra il bersaglio e la linea |
| Bombardamento di una passerella | spezzarla | arrivate lungo il ponte |
| Un informatore da posare di là | atterrare di notte in un prato nemico | si riparte subito |
| Un informatore col paracadute | lanciarlo sul punto | contate il vento |
| Lettura dei teli | fotografare i segnali di chi sta di là | passate all'ora giusta |
| Piccioni per un informatore | lasciare le ceste | bassi: il filo segna dove cadranno |
| Lancio di manifestini | spargerli su un paese | da più in alto si allargano di più |
| Bombardamento delle retrovie | depositi, treni, accampamenti | lungo il bersaglio, a intervalli, in due o tre passate |
| Caccia al sommergibile | trovarlo e costringerlo a galla | arrivate dalla parte del sole; sul gorgo lui non c'è più |

**Il sommergibile.** Si cerca col Lohner, da Parenzo. A galla lo tradisce la scia, ma le vedette vi vedono da uno a quattro chilometri, meno se avete il sole alle spalle. Per immergersi gli serve un minuto e mezzo. Sotto resta un'ombra: si legge dall'alto, non di striscio. L'osservatore vi mette sulla sua rotta e dice quando sganciare. Avete due bombe, che scoppiano a otto metri di fondo: a venti metri dallo scafo fanno paura, entro una decina esce la nafta, a quattro deve tornare su.

**Le autoblindo.** Certe colonne italiane hanno una Lancia in testa e una in coda. Le pallottole ordinarie non bucano i fianchi; il tetto, più sottile, cede solo da vicino e in picchiata ripida. Le perforanti entrano da più lontano, e una bomba leggera a un paio di metri di solito la ferma. Le sue mitragliatrici non si alzano oltre i 35 gradi: scendetele addosso dall'alto. Negli ultimi giorni di guerra, volando con gli italiani, le Lancia sono dalla vostra: risalgono la strada dietro alla colonna in ritirata.

**Due ruote.** Una fila lunga e svelta con i piumetti è una compagnia di bersaglieri ciclisti: a giugno sul Basso Piave, dal 30 ottobre davanti a tutti. Un puntino solo che corre in mezzo alla strada è un portaordini. Le motomitragliatrici rispondono al fuoco, ma solo di fianco e all'indietro: conviene prenderle di fronte.

![La 1ZM del 1918, e la 1Z con due torrette](lancia_1zm.png,lancia_1z.png)

Dopo il lavoro bisogna tornare. Quello che avete visto e fotografato vale solo se arriva a casa.

## I razzi Le Prieur

Si montano dal foglio di carico: sei sullo SPAD VII, otto sul Nieuport 11. Portatevi a duecento metri dal pallone, premete `O` e tenete la mira ferma per un secondo e mezzo: partono sgranati. Poi scartate. Se l'idrogeno prende, la fiammata strina la tela.

![La salva, e il pallone che prende fuoco](razzi_pallone.png)

# Dietro, in prua, sotto il pavimento

Nei biposto e sul Caproni `T` cambia posto. Chi non siete voi continua il suo mestiere.

## Alla mitragliatrice

Il mouse muove l'arma sull'anello, il tasto sinistro spara. Col tasto destro tenuto giù si guarda altrove senza spostarla. Finiti i nastri, `Y` prende il moschetto: un colpo, l'otturatore, un altro colpo. Ci vogliono due braccia sane.

Da dietro si parla al pilota con un colpo sulla spalla: `A` e `D` per andare a sinistra o a destra, `W` e `S` per salire o scendere, `L` per tornare.

## Alla macchina fotografica

`C` fa chinare l'osservatore sul foro nel pavimento. La Lamperti italiana ha ventiquattro lastre; quella austro-ungarica va a magazzini da sei, da cambiare a mano. Per l'ordine ne servono almeno nove buone su dodici.

1. Girate la macchina con le frecce di lato, finché il terreno scorre lungo i fili.
2. Regolate il diaframma con su e giù: più luce c'è, più si chiude.
3. Scattate con `Spazio` agli intervalli scritti sul cartoncino. Con la metà del tempo le lastre si vedono in rilievo.

Un'ala giù, una scossa o una nube rovinano la lastra. A casa, nel rapporto, `L` le mette sul tavolo.

## Al traguardo per le bombe

Dallo stesso foro, quando a bordo ci sono bombe. `Spazio` ne sgancia una quando il bersaglio passa sotto il filo di traverso. Su e giù spostano il filo: più avanti col vento in coda, più indietro col vento contrario.

![Il foro e la macchina Lamperti; il traguardo per le bombe](osservatore_macchina.png,osservatore_traguardo.png)

# La carriera

`F5` apre la carriera. Ci si presenta a un reparto vero, in un giorno vero, da gregario. Se ne tengono sei insieme.

All'inizio si sceglie il **destino**. Quello *clemente* manda in ospedale chi sarebbe caduto. *Com'era davvero* chiude il foglio, e un volo non si può rifare.

Un foglio in rosso c'è, ma il gioco non riesce a leggerlo: sotto c'è scritto perché. Se è del reparto di una mod, basta riaccenderla. Il gioco non ci scrive sopra; `Canc` due volte lo mette in archivio, dentro la cartella `carriera`, e il posto torna libero.

![Gli ordini del giorno e il proprio foglio](carriera_oggi.png)

## Come si va avanti

| Incarico | Che cosa cambia |
|---|---|
| Gregario | un ordine solo; state al vostro posto dietro al capo |
| Capocoppia | un compagno, e due ordini fra cui scegliere |
| Capopattuglia | fino a quattro compagni scelti per nome, la formazione, il proprio segno sull'aereo |
| Comandante | compito e ora li scrivete voi, fino a cinque compagni; date la consegna al reparto |

Gradi, medaglie, trasferimenti e licenze arrivano con la **posta**. Contano gli ordini eseguiti, le vittorie riconosciute, il ritorno a casa. Chi guida risponde di chi non torna. Fra truppa e ufficiali c'è un muro, come allora.

| Tasto | Effetto |
|---|---|
| `Tab` | oggi, posta, libretto, reparto, officina, conti, obiettivi, aereo |
| `Invio` | si vola |
| `S` `N` | si accetta o si rifiuta una proposta |
| `D` `W` | a domani; avanti di una settimana |
| `L` `T` | si chiede una licenza; un trasferimento, dalla pagina del reparto |
| `F6` | il foglio di carico; le bombe da capopattuglia in su |

## L'officina

Ogni aereo del reparto ha un numero, le sue ore e le sue toppe. Un motore rotativo si revisiona ogni 25 ore, uno in linea ogni 50. Oltre la scadenza tira sempre meno. Una macchina molto bucata resta ferma da uno a quattro giorni, e di più se le manca un pezzo.

- `Invio` prende quella macchina. Una di scorta non porta il vostro segno.
- `R` manda il motore in revisione prima del tempo.
- `P` dà la precedenza: un giorno in meno a lei, uno in più a un'altra.

Se le macchine pronte non bastano, qualcuno resta a terra. A volte siete voi.

![L'officina, e la consegna del comandante](carriera_officina.png,carriera_comandante.png)

## La consegna del comandante

Chi comanda un reparto dice come lavora, da domani: come sempre, spingere, risparmiare, stare a terra, addestrare i nuovi. La scelta cambia davvero la guerra di quel settore: più voli portano più lastre e più perdite. In piena battaglia un reparto tenuto a terra viene richiamato dal gruppo dopo tre giorni. Ogni settimana arriva il conto.

## Guidare una pattuglia

Radio non ce n'è. In volo `G` apre la lavagna e un numero dà il segnale: con me, all'attacco, attaccate quello, copritemi, cambiate formazione, a casa. Un compagno obbedisce **se ha visto**: in formazione quasi sempre, nella mischia di rado, oltre gli 850 metri mai.

Il segnale si vede: il braccio sinistro lascia il gas e fa il gesto, le ali dondolano, oppure parte una stella dalla pistola Very. Rossa: attacco. Bianca: con me. Verde: a casa. La vedono anche i nemici, e chi non vi aveva visti può scoprirvi. `7` è un saluto con la mano, anche da gregario (`2`).

Anche gli altri si parlano così. Un compagno indica col braccio dove sono i nemici, il pollice verso il motore vuol dire avaria, i nastri ai montanti dicono chi è il capo. Una riga sullo schermo traduce; si spegne in *impostazioni*, *interfaccia*.

## Come ragionano gli altri

- **Scelgono.** Ognuno conosce le figure che la sua mano gli permette, dalla scivolata al tonneau, e le usa secondo quota, velocità, aereo e carattere. Se sbaglia, si vede.
- **Si coprono.** Il capo sceglie il nemico più isolato, uno resta in quota, chi vede un compagno in difficoltà può andare a liberarlo. Se il capo cade, un altro prende il comando.
- **Sanno smettere, o no.** Con un nemico battuto c'è chi lo lascia andare, chi lo segue senza sparare, chi continua. Un compagno appena perduto pesa.
- **Tentano l'atterraggio di fortuna.** Chi è ferito o ha l'aereo che cede cerca un prato. Può andare male, come a voi.

![In volo, la lavagna dei segnali](carriera_lavagna.png)

# I duelli

`F3` apre quattordici scontri veri del 1917 e del 1918, dai tre palloni di Ancillotto all'ultimo volo di Baracca. Si rivolano dal posto di quasi tutti quelli che c'erano, da una parte e dall'altra. Ogni pagina dice che cosa viene dalle fonti e che cosa è stimato. Com'era andata si legge dopo.

`Tab` passa alla **sfida libera**: un pilota vero, il giorno, la quota, i gregari, chi parte in vantaggio. Lo si incontra solo quando era al fronte, con l'aereo che volava. Ognuno combatte a modo suo.

I duelli non toccano la carriera né la guerra.

![Gli scontri veri, e la sfida libera](duelli.png,sfida.png)

# La guerra che va avanti da sola

Ottantasei reparti hanno ordini propri ogni giorno, dal 10 novembre 1917 al 4 novembre 1918. Quello che fate resta.

- **I comandi** scelgono ogni mattina che cosa conta: guardare, far tacere le batterie, tagliare le granate, liberare il cielo. Sanno solo quello che i loro hanno visto. Un deposito fotografato da voi può diventare il bersaglio di un altro.
- **I cannoni** sono quelli veri: 75/27 e 149/35 dalla nostra parte, 8, 10 e 15 cm dall'altra. Una bomba vicina, anche se non colpisce, manda i serventi al ricovero e per un po' il pezzo tace. Sparano con le granate che hanno. Carri, autocarri e treni le portano, quasi sempre di notte. Un deposito bruciato lascia le sue batterie senza carri per tre notti. Un aereo che passa basso sopra una colonna spaventa i cavalli: i carri si fermano, e qualcuno finisce nel fosso.
- **I bersaglieri ciclisti** e i portaordini in motocicletta sono solo italiani.
- **La fanteria** marcia sulle strade e, davanti alla linea, esce dalle trincee. Se passate bassi si butta nei fossi, e arriva tardi.
- **I ponti d'ottobre** sono tredici, da Pederobba a Revedoli, ognuno con le sue ore: alcuni il cannone li spezza prima di sera.
- **La linea** si muove in giugno e in ottobre. A destino aperto, la testa di ponte del Solstizio dura finché reggono passerelle e granate.
- **Il terreno ricorda**: buche, relitti e campi bruciati restano finché qualcuno li ripara. Le buche hanno conca e orlo veri: una ruota dentro, e ci si cappotta. Se il vostro campo è stato bombardato, prima di scendere guardate dov'è la T: gli avieri la spostano sulla striscia ancora sana.
- **Gli ospedali** hanno la croce sul tetto. Non sono bersagli: chi li colpisce ne risponde.

## L'albo

`F4` è il registro di tutti, alleati e nemici. Le lettere cercano un nome, `Tab` cambia foglio: piloti, classifica, reparti, cronaca, bollettini, comandi, bilancio. `Invio` passa dal pilota al suo reparto, o dalla notizia a chi c'era. I bollettini raccontano la stessa giornata come la scrivevano Roma e Vienna, coi conti veri accanto. `F5` sceglie se la guerra finisce come finì o può andare diversamente.

![La fanteria su un ponte d'ottobre, e una colonna in marcia](ponte_fanti.png,fanteria_marcia.png)

![La classifica di tutto il fronte, e i comandi](albo_classifica.png,albo_comandi.png)

# Il rapporto di volo

Finito il volo, `Invio` lo ripercorre sulla carta. `Spazio` ferma e riprende, le frecce di lato saltano da un fatto all'altro, su e giù cambiano la velocità. I riquadri segnano i momenti notevoli, ciascuno con la sua cartolina. `Tab` passa alle telemetrie: quota, velocità, giri, colpi, danni.

`L` mette sul tavolo le lastre fotografiche: si guardano con la lente e si incollano in un mosaico. In rosso c'è quello che ha trovato l'ufficio. Dove non ha segnato niente, potete cercare voi. Le batterie finte si riconoscono solo in rilievo.

`S` salva il volo e la cartolina. Un volo salvato si riapre così: `ali-di-rame --rapporto volo.volo`.

![Il rapporto, e le telemetrie](rapporto_missione.png,rapporto_telemetria.png)

# Le missioni scritte e l'editor

`F7` apre l'elenco. Quattordici missioni vengono col gioco. Quattro formano la campagna **Solstizio**, sul giugno 1918; sei la campagna **Vittorio Veneto**, dal 27 ottobre alle tre del pomeriggio del 4 novembre. In tutte e due la strada cambia se si riesce o si fallisce. `Invio` vola quella scelta.

## Scriverne una

`N` ne comincia una vuota; `M` apre quella scelta, e di una del gioco fa una copia. A sinistra c'è la carta del Piave, a destra i fogli, che si cambiano con `Tab`.

1. **Missione**: titolo, racconto, giorno, ora, tempo, che cosa segue.
2. **Voi**: aereo, partenza, rotta, compagni, bombe.
3. **Voli**: chi altro è in aria, e che cosa fa: caccia, rotta, scorta, assalto.
4. **A terra**: batterie, contraerea, palloni, nidi, depositi, accampamenti, treni, ponti, colonne di carri, autoblindo, fanteria e bersaglieri ciclisti in marcia.
5. **Scopi**: abbattere, distruggere, proteggere un volo o una cosa a terra, raggiungere, rifornire, resistere, tornare.
6. **Eventi**: dopo un certo tempo, vicino a un punto o raggiunto uno scopo compare un volo, o si legge una frase.

Le cose si trascinano sulla carta, la rotella avvicina. In basso a destra il gioco dice subito che cosa non va. `F5` prova la missione in volo e poi riporta alla carta. `Ctrl+Z` torna indietro, `Ctrl+S` salva.

> Con le sole mitragliatrici si mettono fuori uso i nidi, si incendiano i palloni, si fermano i carri e si disperde la fanteria. Per autoblindo, cataste, ponti, batterie e treni servono le bombe.

## I viveri

Quando lo scopo è rifornire qualcuno, la leva delle bombe lascia una cesta alla volta, ma solo entro due chilometri e mezzo dal posto. Scendete sotto i trecento metri e tirate un momento prima di esserci sopra: la cesta va avanti, e il vento la porta. Quelle che cadono in acqua o lontano sono perse.

![L'editor sulla carta, e l'elenco](editor_carta.png,editor_elenco.png)

## Scambiarle

Ogni missione è un file di testo. `E` la esporta. Per riceverne una basta trascinarla sulla finestra, importarla con `I`, o incollarne il testo con `Ctrl+V`. Di una campagna vanno dati tutti i file. Il formato è spiegato in `data/missioni/GUIDA.md`.

# Joystick e gamepad

`F2` mostra l'apparecchio collegato, che si muove mentre lo muovete, e accanto il profilo in uso. Ce ne sono 35 già pronti: Thrustmaster (fra cui il **TCA Sidestick Airbus Edition** e il suo quadrante), Logitech e Saitek, VKB, VIRPIL, WinWing, Turtle Beach, CH, Microsoft, pedaliere e gamepad.

> Questi profili sono scritti da documenti e banche dati, e non ancora provati sugli apparecchi veri. Se un asse va al contrario o manca, si corregge in un minuto con `G` o con `R`.

- `G` avvia la **guida**: chiede un comando alla volta e aspetta che lo muoviate. `Invio` salta quello che non avete.
- `Invio` assegna la voce scelta; `Canc` la toglie; `R` rovescia un asse.
- **Zona morta**, **curva** e **corsa** si regolano sotto il grafico. `C` calibra, `S` salva.
- `P` apre l'**archivio**: `Invio` usa un profilo, `N` lo copia, `V` ne comincia uno vuoto, `M` gli cambia nome, `Canc` lo butta nel cestino, `I` importa, `E` esporta, `O` apre la cartella.

I profili del gioco non cambiano mai: salvando se ne fa una copia vostra. La scelta resta legata a quell'apparecchio.

Se sul TCA avete spostato la levetta sotto la base, i pulsanti di destra e di sinistra si scambiano: scegliete **TCA Sidestick, base a specchio**.

![L'archivio dei profili](joystick_profili.png)

# Impostazioni, mod e salvataggi

`F10` funziona da ogni pagina e anche in volo. Ogni voce ha la sua spiegazione, vale subito e si salva da sé. `R` la rimette di serie; `Maiusc+R` due volte rimette tutto il foglio.

- **Schermo**: in proporzione, stirato o a multipli interi; intero o in finestra; luminosità, contrasto, colore.
- **Suono**: un volume generale e otto famiglie. «Colpi a segno» è il battito sordo della vostra raffica che entra in un altro aereo: un aiuto, perché in volo il motore lo copriva. A zero è come allora.
- **Tastiera**: 42 comandi, tutti da riassegnare.
- **Gioco**: il grado di difficoltà e le sue sei voci; la velocità va dal 25 al 200 %. Cambia il ritmo, non la fisica. Un duello vinto al rallentatore ha un tempo a parte.
- **Interfaccia**: aiuti, numeri, avvisi, la sezione a raggi X e quanto si vede delle ferite: niente sangue, solo il sangue, tutto. Cambia quello che si vede, non quello che succede.

![Lo schermo, e la tastiera](impostazioni_schermo.png,impostazioni_tastiera.png)

## Le mod

Una mod è una cartella con gli stessi file del gioco, anche solo con le righe che cambiano. Dal foglio **Mod** se ne crea una d'esempio, si leggono e si copiano i dati di serie, si accendono e si ordinano. Il gioco le prova prima e dice quale riga non va. La guida è in `data/MOD.md`.

## Dove stanno le vostre cose

| Sistema | Cartella |
|---|---|
| Linux | `~/.local/share/melchior/ali-di-rame/` |
| Windows | `%APPDATA%\melchior\ali-di-rame\` |

Lì ci sono carriere, diario del fronte, missioni, mod, profili e impostazioni. Per una copia di sicurezza basta copiare la cartella. Disinstallare o aggiornare il gioco non la tocca.

## Se qualcosa non va

| Problema | Rimedio |
|---|---|
| Il gioco non parte dopo aver acceso una mod | avviatelo con `ali-di-rame --senza-mod` |
| «la cartella data deve stare accanto al programma» | estraete tutto il pacchetto, non solo il programma |
| Il joystick non risponde | `F2`, poi `P` per un altro profilo, o `G` per la guida |
| Va a scatti | finestra più piccola, o `F10`, Schermo: controllate con «conta i quadri» |
| Non si sente niente | `0` toglie e rimette il suono |

Le segnalazioni si fanno su [GitHub](https://github.com/Indr1d-C0ld/Ali-di-Rame/issues).

# Tutti i tasti in volo

Sono quelli di serie. Restano fissi `Esc`, `Invio`, le cifre, `F1`, `F2`, `F4`, `F10`, `F11`, `+` e `−`.

| Tasto | Effetto |
|---|---|
| frecce, `A` `D`, `W` `S` | barra, pedaliera, manetta |
| `Spazio`, `O` | fuoco; bombe o razzi |
| `I`, `K` | contatto e poi via i tacchi; toglie il contatto |
| `V` | cambia vista |
| `Q` `E` `X` `Z`, `Maiusc` | la testa: sinistra, destra, dietro, in alto; gli strumenti |
| mouse | lo sguardo, o l'arma dal posto dietro; sinistro: fuoco; destro: di nuovo davanti |
| `T` | cambia posto |
| `C` | dal posto dietro: dall'arma al foro nel pavimento |
| `Y` | sui plurimotori una manetta alla volta; dal posto dietro il moschetto |
| `F5` | luci d'atterraggio |
| `F6` `F7` | SPAD, Bristol, AEG e Gotha: persiane; Camel: miscela; Voisin: silenziatore |
| `F8` due volte | SPAD: via il serbatoio principale |
| `Backspace` due volte | ci si lancia, dove c'è il paracadute |
| `U` | lampada sugli strumenti |
| `J` | carta sul ginocchio |
| `G`, poi 1–7 | segnali alla pattuglia |
| `L`, `P` | si torna a casa; pilota automatico |
| `,` e `.` | tempo più lento, più svelto |
| `F9` | sezione a raggi X |
| `N`, `H` | numeri; elenco dei tasti |
| `Invio`, `R` | rapporto; da capo, dove si può |
| `Esc`, `Pausa` | pausa |
| `+` `−`, `0` | volume, muto |

Nel **volo libero** (`G` dalla scrivania) le cifre rompono un pezzo, `B` sceglie l'avversario, `C` accende la contraerea, `G` mette le truppe a terra, `M` cambia ora e tempo, `Tab` cambia aereo.

# Gli obiettivi

Sono 125, in sette gruppi. Il cerchio di bronzo, argento o oro dice quanto è difficile. Contano i voli finiti, in carriera e fuori; un volo lasciato a metà non conta.

@obiettivi

# Quanto è vero

Ogni numero dei file di dati porta un segno: **F** se ha una fonte, **C** se è calcolato, **S** se è una stima dichiarata. Le fonti stanno nell'enciclopedia e nei dossier in `docs/ricerca/`.

Alcune cose che conviene sapere:

- **Le altezze sono vere**, un punto ogni cento metri, ma contate dalla pianura vicina e non dal mare. Il vento non segue ancora le valli.
- **I tedeschi** ci sono dal novembre 1917 al marzo 1918: si volano nelle sortite libere e nei duelli, non in carriera.
- **Non ci sono tutti gli aerei.** Mancano per esempio gli SP.4 e i ricognitori della Marina, da una parte e dall'altra; sul mare non ci sono ancora le navi.
- **La carriera** usa gradi e medaglie documentati; quanto merito serva per averli è una stima. Lo stesso vale per i tempi dell'officina.
- **Le tavole degli strumenti** di alcuni aerei austro-ungarici sono ricostruite per analogia, dove non abbiamo trovato fotografie.
- **Missioni e piccoli episodi** delle due campagne sono inventati; date e fatti generali no.

## Licenze

Il programma è libero, con licenza GNU GPL 3.0. Usa SDL3 e toml++. Le fotografie d'archivio dell'enciclopedia sono di pubblico dominio o con licenza Creative Commons: autore, licenza e modifiche stanno accanto a ognuna, e nella voce «Le fotografie d'archivio».

Codice, dossier e versioni nuove: [github.com/Indr1d-C0ld/Ali-di-Rame](https://github.com/Indr1d-C0ld/Ali-di-Rame).
