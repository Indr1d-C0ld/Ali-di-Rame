# 35. I comandi che decidono

Scritto il 27/12/2026. Terza tappa del piano della guerra a terra ([dossier 34](34_guerra_a_terra.md)). Segni: **[F]** fonte, **[S]** stima dichiarata, **[M]** misurato nel gioco.

## 1. Che cosa c'era prima

Voli e cannoni sceglievano a caso dentro il loro settore. Una lastra faceva conoscere una batteria, ma nessuno, sapendolo, cambiava idea.

## 2. Che cosa dicono le fonti

| Che cosa | Dato | Fonte |
|---|---|---|
| Preparativi austro-ungarici | notati fra marzo e aprile 1918, senza sapere dove né quando | [F] S1 |
| Attacco sul Piave | dato per certo il 28 maggio, da prigionieri, disertori, diplomazia | [F] S1 |
| Metà giugno | saputo il 4; il 9 l'artiglieria nemica è quasi al completo | [F] S1 |
| L'ora esatta | saputa il 14 giugno, da telefonate intercettate e disertori | [F] S1, S2 |
| Fuoco anticipato | in alcuni settori i cannoni italiani precedettero quelli nemici | [F] S2 |
| Prima di Vittorio Veneto | gli austro-ungarici aspettavano un attacco in qualsiasi momento | [F] S2 |
| Uffici informazioni d'armata | si occupavano anche di pianificare le ricognizioni aeree e le osservazioni dai palloni | [F] S2 |
| Elenco delle batterie nemiche | registro con le fotografie, carte stampate, batterie finte riconosciute: uso **britannico** | [F] S3 |
| Caccia raccolta sul Piave a giugno | squadriglie concentrate da Piccio | [F] S4, voce non tutta documentata |

**Non trovato**: come un comando italiano o austro-ungarico pesasse le proprie scelte, chi assegnasse giorno per giorno i compiti alle squadriglie, che cosa sapessero gli austro-ungarici dei cannoni italiani. La voce «Air Warfare (Italy)» di 1914-1918 Online non rispondeva il 27/12/2026: da rileggere.

Fonti, lette il 27/12/2026. S1 e S2: Ministero della Difesa, *The Secret War on the Italian Front*, [p. 104](https://musei.difesa.it/allegati/The%20Secret%20War%20on%20the%20Italian%20front%20WWI%201915-1918/files/basic-html/page104.html) e [p. 105](https://musei.difesa.it/allegati/The%20Secret%20War%20on%20the%20Italian%20front%20WWI%201915-1918/files/basic-html/page105.html). S3: [britishartillery.co.uk](https://britishartillery.co.uk/p_artyint-cb.htm), letta in parte. S4: [Pier Ruggero Piccio](https://en.wikipedia.org/wiki/Pier_Ruggero_Piccio), solo in estratto.

## 3. Come funziona

`nucleo/comandi.hpp`, `comandi.cpp`. Dieci comandi: cinque settori, dalla foce all'Altopiano, per ognuna delle due parti. Ogni mattina ognuno guarda:

- da quanti giorni non si fotografa ogni tratto di linea (24 strisce);
- quante batterie e depositi nemici ha segnati sulla carta;
- quanti pezzi propri sono fuori uso, quante granate restano, quanti equipaggi mancano in sette giorni;
- le voci di un attacco.

Dei nemici sa solo quello che i suoi hanno visto. Poi sceglie una di sette intenzioni [S]:

| Vuole | Che cosa cambia |
|---|---|
| guardare | più ricognizioni, sui tratti lasciati indietro |
| far tacere le batterie | più direzione del tiro, più controbatteria, sulla batteria cerchiata |
| tagliare le granate | bombardieri e attacchi sul deposito cerchiato |
| liberare il cielo | più scorte; la caccia dei settori vicini viene in aiuto |
| appoggiare chi combatte | in battaglia: passerelle, attacchi al suolo |
| aspettare l'attacco | lastre e controbatteria prima che il nemico apra il fuoco |
| risparmiare | meno voli, meno granate |

Un'idea tiene almeno qualche giorno; dopo una settimana pesa meno. Se un settore resta cieco da più di otto giorni, i ricognitori dei vicini ci vanno.

**Il 15 giugno** le batterie italiane aprono il fuoco fra le 2.20 e le 2.45 solo nei settori dove si conoscono almeno quattro batterie nemiche [S il numero].

## 4. Che cosa cambia chi vola

- Tre ordini su cinque [S] per lastre, tiro e bombardamento vanno sul bersaglio del comando: sul foglio lo dice una riga rossa, col motivo.
- In carriera il compito che serve al comando esce più spesso.
- Quello che si riporta sulle lastre entra nella carta. Se poi un altro lo distrugge, la cronaca scrive «Era sulle vostre lastre».
- Nell'albo (F4) il foglio **Comandi** mostra settore per settore che cosa si vuole, che cosa si sa, la carta coi bersagli cerchiati e i voli di oggi.

## 5. Misure [M]

| Che cosa | Valore |
|---|---|
| Intenzioni usate in cinque mesi | 7 su 7; circa 1,8 cambi al giorno su dieci comandi |
| Batterie che il 15 giugno tirano prima delle tre, nel settore meno conosciuto | nessuna; 29 se il giorno prima se ne riportano le lastre |
| Un mese, otto mondi: depositi nemici saltati | 30; 41 se qualcuno fotografa un settore un giorno sì e uno no |
| Pezzi nemici fuori uso, stesso confronto | 568; 613 |
| Voli e perdite dell'anno, tre semi | vicini a prima: voli entro il 2 %, perdite nella stessa fascia |

Gli otto mondi sono pochi: la direzione è quella attesa, la misura esatta no.

## 6. Che cosa manca, detto chiaro

- I comandi non spostano truppe. *(Dal 27/12/2026 la linea si muove, ma non perché lo decidano loro: [dossier 36](36_linea_mobile.md).)*
- L'albo mostra anche le carte del nemico, come già fa coi suoi piloti.
- Quello che dicono gli informatori non entra ancora nella carta.
- I caccia non ricevono un bersaglio, solo un settore e un motivo.
