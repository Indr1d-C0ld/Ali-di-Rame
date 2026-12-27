# Il fronte che va avanti da solo, e l'albo

Come è fatta la simulazione della guerra degli altri (`engine/nucleo/src/fronte.cpp`, `attorno.cpp`, `albo.cpp`), su che cosa è tarata e che cosa è stima. Scritto il 24/12/2026.
Le fonti dei dati sono nei dossier 09 (assi, gradi, tattiche), 10 (aerei) e 11 (reparti). Qui: **[F]** una fonte lo dice, **[C]** un calcolo, **[S]** una stima nostra, dichiarata.

## 1. Tre maglie, un mondo solo

| Maglia | Dove | Passo | Che cosa si calcola |
|---|---|---|---|
| Larga | tutto il fronte, ogni giorno dal 10 novembre 1917 al 4 novembre 1918 | un minuto in rotta, venti secondi in uno scontro | ordini, decolli, rotte, incontri, vittorie, perdite, ferite, licenze, arrivi, promozioni |
| Stretta | entro 7,6 km da chi gioca | 1/480 di secondo | la fisica intera: gli stessi voli, con le stesse persone |
| Il ritorno | a sortita conclusa | — | quello che è successo nella maglia stretta riscrive la maglia larga |

- Tutto discende da un seme e dal diario delle sortite volate (`fronte.txt`, si aggiunge in coda). A parità di questi due il mondo è identico, andando avanti e tornando indietro: c'è una prova che lo controlla.
- Un anno di guerra si rifà in poco più di un secondo; una tappa al mese evita di ripartire sempre da capo.
- Un volo entra nella scena quando arriva a 7,6 km, fuori vista; ne esce oltre 10,5 km. Al massimo quattordici aerei insieme.
- Un volo già passato davanti a chi gioca non viene più calcolato dalla maglia larga: vale quello che si è visto.

*(Dal 27/12/2026 i compiti e i luoghi dei voli non escono più solo a caso: li orienta ogni mattina il comando di quel settore, [dossier 35](35_comandi.md).)*

## 2. Le persone

- **Documentate**: 75, da `data/reparti/piloti.toml`, più i comandanti di cui si sa solo il cognome (non hanno un nome di battesimo inventato: il foglio dice che del resto non si sa niente).
- **Generate**: tutte le altre, circa 1.600 in un anno. Nome, luogo di nascita e lingua vengono dagli elenchi di `nomi.toml`, con le proporzioni dell'esercito austro-ungarico.
- **Il carattere** sono sette tratti da 0 a 1: mira, mano, coraggio, prudenza, disciplina, occhi, comando. Un tratto è segnato in rosso nell'albo solo se una fonte lo dice; il numero che gli si dà è sempre **[S]**.
- Gli stessi tratti guidano il pilota nella fisica intera: quanto lontano vede, quanto anticipa, quando attacca, quando molla, se resta in formazione. Non ci sono aiuti nascosti per nessuno.
- **Il volto** della fotografia è di fantasia per tutti, e per le persone vere il foglio lo scrive.

## 3. Il destino

- **Aperto** (di serie): al 10 novembre 1917 c'è chi c'era davvero, con le vittorie che aveva. Da lì in poi decide questa guerra.
- **Storico** (F5 nell'albo, dalla scrivania degli ordini): chi le fonti nominano è ferito, preso o cade nel giorno vero. Gli scontri di prima restano aperti, quindi può anche cadere prima.
- In tutti e due i casi il foglio riporta in fondo «Nella storia», con quello che successe davvero.
- **Chi gioca** ha un foglio per parte. In una sortita singola non muore mai per l'albo: se l'aereo è perduto «torna al reparto». La morte del pilota è materia della carriera.

## 4. Taratura

Tre semi (1918, 7, 42), campagna intera. I numeri veri sono quelli dei dossier 09 e 11.

| Che cosa | Simulazione | Vero |
|---|---|---|
| Voli della 70ª nel 1918 | 1.300–1.335 | 1.357 [F] |
| Voli della 76ª nel 1918 | 2.448–2.626 | 2.464 [F] |
| Voli di una squadriglia da ricognizione nel 1918 | 143–196 | 170–290 [F debole] |
| Un combattimento ogni… voli | 5–18 secondo il reparto | Eleuteri 6, Avet 11 [F] |
| Perdite nel solstizio, alleati / austro-ungarici | 23/34, 20/23, 23/34 secondo il seme | 42 aerei austro-ungarici e 31 alleati secondo le fonti del dossier 09, che non concordano fra loro |
| Vittorie riconosciute su quelle chieste | 68–82 % | non si conosce |
| Durata media di un volo | 1,1 ore | circa 1,5 per la caccia: **la nostra è corta** |
| Vittorie britanniche in un anno | 119–164 | circa 400 rivendicate: **le nostre sono poche** |

Le due differenze in neretto sono note e lasciate così: allungare i voli o alzare le vittorie britanniche sbilanciava le perdite austro-ungariche, che sono il dato più solido.

## 5. Le stime dichiarate [S]

- Probabilità al minuto di incontrarsi 0,145 per distanza e quota; di colpire in un giro di venti secondi 0,098 per rapporto di forze, sorpresa e coraggio.
- La contraerea lontana: 5,5 per centomila al minuto oltre la linea.
- Che cosa abbatte un aereo colpito: il fuoco 24 %, il legno 9 %, il motore 36 %, il pilota il resto. Chi ha il paracadute: un austro-ungarico su quattro dall'aprile 1918 (che qualcuno l'avesse è [F], la quota no).
- Il riconoscimento: 96 % se si è visto da terra, 62 % se è caduto lontano oltre la linea; le vittorie credute ma non vere passano al 20 % per gli italiani, 42 % per gli austro-ungarici, 80 % per i britannici, che contavano anche i «fuori controllo» [F per la regola, S per i numeri].
- Le soglie delle medaglie: non erano scritte, le nostre sono dedotte dagli assi dei dossier.
- L'intensità dei giorni di battaglia, le licenze (le decide la stanchezza accumulata, non il calendario), i giorni d'ospedale, il tempo che ci mette un novellino ad arrivare.
- *(Dal 27/12/2026 vale solo dove non c'è un fronte, cioè nei duelli: altrove sparano le batterie vere, [dossier 34](34_guerra_a_terra.md).)* L'artiglieria di fondo vicino alla linea: un colpo ogni 38 secondi nei settori calmi, ogni 9 in quelli vivi, quasi uno al secondo il 15 giugno.
- Sedici palloni, otto per parte, sempre negli stessi prati.

## 6. Quello che manca, detto chiaro

- Mancano i reparti **tedeschi** (in Italia fino al marzo 1918), quelli **francesi** e quelli della **marina**: per loro non abbiamo ancora un ordine di battaglia affidabile.
- Molti voli del giorno non si possono incontrare perché il loro aereo non ha ancora un modello (Phönix D.II, Pomilio, Nieuport…): nell'albo ci sono, nel cielo no. Quando questo dossier fu scritto, il 15 giugno alle 9.18 ne aveva uno solo su nove; da allora si sono aggiunti nove aerei, ultimi il Phönix C.I e lo SPAD XIII (26/12/2026). Un reparto può ora avere due tipi insieme (`misti` in `piave.toml`): la 91ª, la 71ª e la 77ª.
- Le colline e il Grappa sono piatti per la fisica: gli scontri lassù succedono, ma nessuno ci sbatte.
- Un volo che attraversa la scena non riceve ancora il fuoco contraereo della linea che passa.
- Le vittorie condivise sono contate intere a ciascuno, come facevano loro [F]: la somma delle vittorie supera quella degli aerei caduti.

## 7. Come si controlla

- `prove -tc="fronte*"`, `-tc="albo*"`: dati, identità del mondo, conti che tornano (i voli per mese, per tipo d'aereo e totali sono lo stesso numero), nessuno che vola dopo morto, diario rovinato, destino storico, incontri con nome e cognome mai doppi, tutte le lettere di tutti i nomi nei caratteri.
- `ali-di-rame --prova-albo uscita.bmp aaaammgg:ora [tasti] [diario]` fotografa l'albo a qualunque data.

## 8. Il primo giorno del solstizio

Il 15 giugno 1918 il bollettino dice «tempo cattivo salvo le prime ore», ma il dossier 09 ha vittorie italiane alle 7.10, alle 12.30 e alle 12.45. Col guasto alle 8 il giorno più duro della battaglia restava quasi vuoto in uno dei quattro mondi di prova (2 scontri). Col guasto alle 10, ora solare, ce ne sono 5, 7, 10 e 11 secondo il seme, su 329–371 voli. È una scelta nostra **[S]** che tiene insieme le due fonti.
