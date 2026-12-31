# Inventario per le prossime revisioni

27 dicembre 2026. Scritto dopo la versione 1.0.0, aggiornato con la 2.15.0. Raccoglie i «che cosa manca» dei [dossier](ricerca/) e quello che non abbiamo potuto provare.

**Tipo**: *provare* (c'è già, va controllato dal vero), *studiare* (servono fonti o una scelta), *fare*, *migliorare*. **Peso** (alto, medio, basso) è quanto cambia per chi gioca. **Fatica** (piccola, media, grande) è un giudizio, senza tempi.

## 1. Da provare dal vero

Il gioco si controlla da solo con 648 prove, ma senza finestra, senza altoparlanti e senza apparecchi.

| Che cosa | Peso | Fatica | Che cosa guardare |
|---|---|---|---|
| Windows 10 e 11 veri, giocando: le prove automatiche passano su Windows Server 2025 | alto | piccola | avvio, SmartScreen, accenti nei percorsi, salvataggi, schermo intero, scala del desktop |
| Thrustmaster TCA Sidestick e quadrante | alto | piccola | versi degli assi, i 17 pulsanti, la levetta sotto la base; poi `provato = true` nel profilo |
| Schermo intero, due monitor, 4K, frequenze alte | alto | piccola | i tre modi dell'immagine, scatti, passaggio fra finestre |
| Suono ascoltato da una persona | alto | media | equilibrio delle sette famiglie, fatica dopo mezz'ora |
| La campagna «Vittorio Veneto» giocata a mano | alto | piccola | difficoltà del ponte e del pallone: provate solo col pilota automatico |
| Una carriera lunga giocata a mano | alto | media | ritmo delle promozioni, noia, difficoltà, chiarezza degli ordini |
| Vibrazione dei gamepad, finestre per aprire i file | medio | piccola | Linux e Windows |
| Altri Linux: Fedora, Arch, Ubuntu | medio | piccola | librerie del desktop che il pacchetto generico dà per presenti |
| Gli altri profili di joystick | medio | — | servono segnalazioni di chi li possiede |

## 2. Accoglienza

| Che cosa | Tipo | Peso | Fatica |
|---|---|---|---|
| La scuola provata da chi non ha mai volato: si capisce, i voti sono giusti, manca una lezione? | provare | alto | piccola |
| I gradi «allievo» e «pilota» giocati a mano: gli aiuti si sentono o danno fastidio? | provare | alto | piccola |
| Lezioni che mancano: bombardamento, fotografia, navigazione, volo di notte | fare | medio | media |
| La stessa campagna su Linux e su Windows: oggi lo stesso seme dà due guerre diverse, perché GCC e clang tirano in ordine diverso i dadi scritti nella stessa riga (un centinaio di righe). Serve un segno nel diario, o cambiano le campagne già cominciate | fare | medio | media |
| **Inglese in gioco**, poi tedesco: testi fuori dal codice, 138 voci da tradurre | fare | alto | grande |
| Accessibilità: caratteri più grandi, colori per chi distingue male rosso e verde, avvisi scritti per i suoni | migliorare | medio | media |
| Filmati e animazioni nuovi per README e pagina: quelli di prima mostrano solo i primi due aerei | fare | medio | piccola |
| Firma digitale del programma per Windows | studiare | medio | piccola |

## 3. Il mondo

| Che cosa | Tipo | Peso | Fatica | Che cosa apre |
|---|---|---|---|---|
| **Il vento fra i monti**: brezze di valle, sottovento, rotori sulle creste; nebbia che riempie le valli | studiare, fare | medio | media | l'Altopiano diverso ogni ora |
| Teleferiche, mulattiere, trincee e baracche di montagna | fare | medio | media | bersagli dell'Altopiano |
| **Fanteria che combatte**: oggi marcia, passa i ponti e va all'assalto; mancano il fuoco, le pattuglie, i prigionieri, le trincee in rilievo | fare | alto | grande | bollettini più veri, appoggio da vicino |
| **Che cosa fanno davvero le armi ai corpi**: pilota, equipaggi, fanti, serventi, cavalli e muli. Pallottole, schegge, onda d'urto, fiamme e crolli, diversi per arma, munizione, distanza e punto colpito; poi chi urla, chi si trascina, chi soccorre, chi non torna. Realistico, duro quando lo era, mai compiaciuto. Richiesta del 28/12/2026 | studiare, fare | alto | grande | medicina di guerra del 1917-18, balistica delle ferite, ustioni; **fatto per la 2.4** ([dossier 51](ricerca/51_corpi_e_condotta_a_terra.md)); mancano le grida |
| **Il corpo a strati**, per la voce qui sopra: scheletro, muscoli, organi, vasi, volume e pressione del sangue, respiro, dolore, coscienza; uomini, cavalli e muli. Emorragie, shock, fratture, ustioni, mutilazioni e smembramenti solo dove arma, energia e distanza li causerebbero. Il sangue si comporta da liquido: schizza, cola, impregna, si asciuga, macchia panni, legno, terra e abitacolo. **Un modello solo per tutti**: vale allo stesso modo quando a colpire e a essere colpite sono le unità guidate dal gioco, fra loro, in volo e a terra; la vista a raggi X resta per i colpi nostri. Si parte dal pilota di oggi (`corpo.cpp`). Richiesta del 28/12/2026 | studiare, fare | alto | grande | referti e statistiche di guerra, balistica terminale, fisiologia dell'emorragia; un'impostazione per quanto se ne vede; **fatto per la 2.4** |
| **La sezione a raggi X**, in un angolo dello schermo come in World of Tanks: il mezzo o il corpo che abbiamo colpito, in trasparenza, con traiettoria, penetrazione, rimbalzo o scoppio, pezzi e organi toccati, danno e ferite. Si accende e si spegne; si rivede nel rapporto. Richiesta del 28/12/2026 | fare | alto | grande | i dati ci sono già per gli aerei (strati attraversati da ogni colpo); **fatto per la 2.4** |
| Contraerea della linea anche sui voli degli altri | migliorare | medio | piccola | |
| Colonne lette sulle lastre; colonne con viveri, acqua, fanteria, feriti | migliorare | medio | media | |
| Le notizie degli informatori sulla carta dei comandi | fare | medio | piccola | |
| Bersaglio preciso anche per la caccia | migliorare | medio | piccola | |
| La linea che cambia ora per ora il 15 giugno; la striscia fra vecchio e nuovo Piave | migliorare | medio | media | |
| Le batterie riaprono al posto giusto rileggendo un volo dal disco | migliorare | basso | piccola | |
| Campi finti di febbraio 1918, da usare in volo | fare | basso | piccola | |

## 4. Aerei e reparti

Ordine di lavoro dal [dossier 29](ricerca/29_mezzi_mancanti.md), senza ciò che è già fatto.

| Che cosa | Peso | Fatica | Perché |
|---|---|---|---|
| Bristol della Z Flight, prima del 3 luglio 1918 | piccolo | bassa | volavano col 34 Squadron; manca la data d'arrivo ([dossier 58](ricerca/58_bristol_f2b.md)) |
| Nieuport 27 anche ad altre squadriglie (74ª, 75ª, 81ª, 83ª) e ai francesi | medio | media | oggi ce l'ha solo la 79ª; date e insegne nel [dossier 57](ricerca/57_nieuport27.md) |
| Ricognitori e bombardieri della Marina (FBA, Macchi L.3 e M.8, battelli K), la stazione di Pola, le navi | medio | grande | gli idrocaccia e il Lohner ci sono dalla 2.15 ([dossier 63](ricerca/63_macchi_m5.md), [64](ricerca/64_brandenburg_w18.md) e [65](ricerca/65_lohner_l.md)); chi scortavano, no |
| Ca.5 | medio | grande | la notte dalle due parti; l'AEG G.IV c'è dalla 2.10 ([dossier 59](ricerca/59_aeg_g4.md)), il Gotha dalla 2.12 ([dossier 61](ricerca/61_gotha_g4.md)) |

**Aerei che ci sono, da rifinire**: Caproni troppo lento sopra i 3.000 metri, con bombe da 260 mm e volo in formazione che mancano; tavole degli strumenti di Aviatik, Phönix e UFAG da confrontare con fotografie; Aviatik serie 238 e 338; altre livree per Phönix D.I, D.II e C.I, UFAG, SPAD VII; segno del 45 Squadron; radio e supporto per la macchina fotografica del C.I.

## 5. A terra

| Che cosa | Peso | Fatica | Perché |
|---|---|---|---|
| 105/28, 149/12, 102/35 su autocarro, obice da 30,5 cm; pezzi britannici | medio | media | completano le batterie; quante fossero va trovato |
| Trattori e pariglie che portano via i cannoni | medio | media | oggi una batteria cambia posto senza farsi vedere |
| Motociclisti austro-ungarici, sidecar e motolettighe Frera | basso | piccola | portaordini, ciclisti e motomitragliatrici italiani ci sono dalla 2.11 ([dossier 60](ricerca/60_moto_e_ciclisti.md)); di là si sa solo che c'erano, su Puch |
| Hangar Bessonneau e campi diversi fra loro; campi abbandonati senza tende | medio | piccola | si vedono a ogni decollo |
| Carri dei feriti e posti di medicazione | medio | piccola | completano la sanità |

## 6. Carriera, storia, combattimento

| Che cosa | Tipo | Peso | Fatica |
|---|---|---|---|
| **Vita di reparto**: lettere, mensa, amicizie, funerali, giornali, fotografie di gruppo | studiare, fare | alto | media |
| **Uomini a terra per mancanza di macchine** anche nei voli che il fronte calcola da sé | migliorare | medio | piccola |
| Le vittorie divise fra più piloti, secondo gli usi di ciascun esercito | studiare | medio | piccola |
| Altre campagne scritte: Vittorio Veneto, Natale 1917, il fronte visto da una Flik | fare | alto | media |
| Altri duelli documentati e altri assi | studiare | medio | media |
| L'automatico che mitraglia e bombarda meglio: «A volo radente» gli riesce due volte su quattro | migliorare | medio | media |
| Correzione del tiro fatta da chi gioca, coi segnali veri | fare | medio | media |
| Regolamenti di promozione, originale con le figure dell'istruzione di Piccio (il testo c'è, dossier 48), colori veri | studiare | medio | serve un archivio |
| Pistola del pilota: nessuna prova trovata per il 1917–18 su questo fronte | studiare | basso | piccola |
| Brandelli di pallone addosso all'aereo; la mano sulla Lewis guardando in su | fare | basso | piccola |

## 7. Editor, mod, strumenti

| Che cosa | Tipo | Peso | Fatica |
|---|---|---|---|
| **Mod che aggiungono aerei nuovi**, non solo che cambiano quelli di serie | studiare, fare | alto | grande |
| Mod attive senza riavviare il gioco | migliorare | medio | media |
| Una campagna in un file solo, da scambiare; una raccolta di missioni della comunità | fare | medio | piccola |
| Editor: eventi più ricchi, dialoghi, condizioni combinate, colonne in marcia | migliorare | medio | media |
| Editor: mettere un sommergibile in una missione; oggi c'è solo negli ordini e in carriera | fare | medio | media |
| Replay in tre dimensioni con cinepresa libera, ed esportazione in video | fare | medio | media |
| Compilazione e prove automatiche su GitHub a ogni modifica: **fatto per la 2.4.1** | fare | medio | piccola |
| Pacchetti Flatpak o AppImage per gli altri Linux | studiare | medio | piccola |
| File molto lunghi da dividere: `app/main.cpp`, `app/volo.cpp`, `app/albo.cpp` | migliorare | basso | media |

## 8. Dopo il trailer: le richieste del 28 dicembre 2026

Analisi, fonti e proposte nel [dossier 48](ricerca/48_dopo_il_trailer.md).

| Che cosa | Tipo | Peso | Fatica |
|---|---|---|---|
| **Gli uomini camminano sulle punte**: **fatto nella 2.1**, tallone, pianta e punta, marcia e corsa | migliorare | alto | media |
| **Spari veri**: registrazioni libere, con le varianti di quando colpiscono noi e quando colpiamo un altro: **fatto nella 2.1** | fare | alto | media |
| **Crateri e danni a terra procedurali**, di bombe e artiglieria: **fatto nella 2.2** ([dossier 49](ricerca/49_crateri.md)) | fare | alto | media |
| **Piloti che ragionano**: acrobazia secondo abilità, scelta secondo la situazione, tattica di pattuglia, trattamento dei vinti, atterraggi di fortuna di tutti: **fatto nella 2.3** ([dossier 50](ricerca/50_piloti.md)) | fare | alto | grande |
| **Gesti visibili dalla cabina**: ali, braccia, razzi, nastri del capo: **fatto nella 2.3** | fare | alto | media |
| **Condotta a terra**: fanteria, batterie, contraerea: **fatto per la 2.4** ([dossier 51](ricerca/51_corpi_e_condotta_a_terra.md)) | studiare, fare | alto | grande |
| **Colpi, rotture e schianti veri**: registrazioni libere per tela, legno, metallo, pezzi che si staccano e atterraggi di fortuna: **fatto per la 2.4** ([dossier 04](ricerca/04_suono.md)). Restano vetro, cavi e fuoco | fare | alto | media |
| **Nubi diverse, agguati dal sole e dalle nubi, colpi in acqua e nel fango**: **fatto per la 2.4** ([dossier 52](ricerca/52_nubi_agguati_e_acqua.md)). Restano le granate inesplose, la corrente che porta la schiuma | fare | medio | media |
| **Scoppi, fiamme e schianti**: il serbatoio nel fuoco, la terra che si ara, i feriti graduati: **fatto per la 2.5** ([dossier 53](ricerca/53_fuoco_e_schianti.md)) | fare | alto | grande |
| **Inglese completo** e scelta della lingua | fare | alto | grande |

## 9. L'ordine che proponiamo

1. **1.0.x, quello che si trova provando**: Windows vero, TCA Sidestick, schermo, suono, una carriera giocata a mano.
2. **1.1, l'accoglienza**: pagina del titolo, scuola di volo, difficoltà in gradi. **Fatta**, come 1.4.
3. **1.2, il fronte si riempie**: Pomilio PE, R.E.8, cavalli e carri, batterie vere. **Fatta.**
4. **1.3, la battaglia finale**: ponti d'ottobre, fanteria che si muove, campagna di Vittorio Veneto, SVA 5. **Fatta.**
5. **2.0, le montagne**: il rilievo nella fisica, i reparti dell'Altopiano, i reparti tedeschi. **Fatta.**
6. **2.1, passo e suoni**; **2.2, crateri**; **2.3, i piloti**; **2.4, la condotta a terra**; **2.5, fuoco e schianti**; **3.0, l'inglese**. **Dalla 2.1 alla 2.5 sono pubblicate.**

L'inglese conviene cominciarlo presto: ogni testo nuovo scritto nel codice rende più lunga la traduzione.
