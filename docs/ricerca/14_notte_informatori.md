# Dossier 14. La notte e i voli per gli informatori

24 dicembre 2026. Il cielo di notte, chi vola e chi cerca al buio, e le cinque missioni per il servizio informazioni: posare un uomo, lanciarlo, leggere i suoi segnali, rifornirlo, spargere manifestini. **[F]** fonte, **[C]** calcolo, **[S]** stima dichiarata. Le fonti A e F01–F62 sono nei dossier [10](10_aerei_equipaggi.md) e precedenti.

## 1. Il cielo

- Sole, luna, fase, pianeti e stelle si calcolano per la data e l'ora, sopra il Piave [C]. Controlli: eclisse di luna del 28 dicembre 1917 ritrovata dal calcolo; Orione, Aquila e Carro al loro posto.
- **La Nova dell'Aquila** si accese l'8 giugno 1918, al massimo il 9, una settimana prima del Solstizio; perse tre grandezze in circa dodici giorni [F63]. Nel gioco c'è solo nelle notti in cui c'era.
- Quanto lontano si distingue una sagoma: un quarto del giorno con la luna piena, un ventesimo a stelle [S].
- L'ora che si legge sull'ordine è quella legale di allora; il cielo segue quella solare.

## 2. Partire e tornare

- Si parte uno alla volta, con lampade piccole; i lumi si accendono per chi torna [F A48].
- La striscia segnata con benzina accesa è in un diario del 1918 [F65], di un altro fronte. La disposizione dei nostri fuochi è [S].
- I fuochi del campo si accendono solo per i propri aerei in arrivo o in partenza, e si spengono subito dopo.
- Lumino in cabina: tasto U.

## 3. I proiettori

- Un proiettore austro-ungarico con apparecchio d'ascolto è in una fotografia del 1° maggio 1918, forse presso San Stino [F64]. Linee di proiettori a gruppi di tre: [F A23].
- Diametri, portata e tempi di quelli usati qui: **non trovati**. Portata utile 3,3 km, fascio di 2,4°, errore dell'ascolto, ritardo della mano: [S].
- L'ascolto dipende dal rumore: col motore al minimo si passa più facilmente. Una nube ferma il fascio.
- Chi vira stretto esce dalla luce; chi va dritto ci resta. Chi è illuminato ha l'occhio abbagliato.
- La contraerea al buio tira a orecchio, molto peggio; quando il fascio tocca, tira come di giorno.

## 4. I cinque voli

| Volo | Che cosa si fa | Il fatto da cui viene |
|---|---|---|
| Un informatore da posare | atterrare di notte su un prato, farlo scendere, farsi girare la coda, ripartire prima della pattuglia | De Carlo e Bottecchia, notte del 31 maggio 1918, bordo del campo di Aviano [F, dossier 10 §6.1] |
| Un informatore col paracadute | botola, strappo vincolato, vento | Tandura, notte dell'8–9 agosto 1918 [F, ivi] |
| I segnali dell'informatore | passare all'ora fissata, fotografare le lenzuola, rispondere con una raffica | De Carlo a Vittorio [F, ivi] |
| Piccioni per un informatore | tre ceste vicino a una lanterna | primi piccioni il 14 giugno 1918 [F, ivi] |
| Lancio di manifestini | pacchi che si aprono, fogli che vanno col vento | circa 60 milioni di fogli dal 15 maggio al 1° novembre 1918, con tutti i mezzi [F A51] |

- Gli aerei veri erano un Voisin col silenziatore e un SP.4. Il Voisin c'è dalla 2.13 ([dossier 62](62_voisin.md)); per l'SP.4 fa le veci il SAML, e l'enciclopedia lo dice.
- La botola può incepparsi: a Tandura si aprì al secondo strappo [F]. Qui succede una volta su due [S].
- Di informatori austro-ungarici portati in aereo dietro le linee italiane non ho trovato notizie: chi vola con loro non riceve queste missioni, solo i manifestini.
- La carta austro-ungarica: un giornale neozelandese del 29 giugno 1918 parla di fogli lasciati da aviatori, tirati coi mortai o lasciati fra le linee [F66, letto solo nell'estratto della ricerca].

## 5. Che cosa cade, e come

| | Scende a | Da dove viene il numero |
|---|---|---|
| Uomo col paracadute | 5,4–5,8 m/s; la seta è piena dopo 35–40 m | resistenza della calotta [C]; tempi di apertura [S] |
| Cesta | circa 6 m/s | [C] su dimensioni [S] |
| Foglio | 1,05 m/s | mezzo foglio da 80 g/m² che scende di piatto [C] |
| Nuvola di fogli | si allarga come il fumo | diffusione 3,4 m²/s [S] |

Dal foro nel pavimento il filo mostra il punto di caduta col vento di quel momento.

## 6. Conseguenze

- L'informatore arrivato resta di là per settimane [S]. I suoi messaggi indicano retrovie, treni e depositi che nel gioco esistono davvero in quel punto.
- Se la pattuglia lo prende, tace, e il giorno dopo l'ordine di volo lo dice.
- Prati, posti della lanterna, codice delle lenzuola, tempi dell'allarme e della pattuglia: [S].

## 7. Difetti trovati lavorando qui

- **Atterraggio**: il pilota automatico tirava la barra al petto a 80 km/h, appena toccata terra; l'aereo rimbalzava sul pattino, stallava e perdeva un'ala. Ora aspetta che l'ala abbia smesso di portare.
- **Paracadute**: la seta si apriva quasi subito, con uno strappo inverosimile.
- **Manifestini col vento forte**: la quota si regolava sulla distanza dal bersaglio e non dal punto di lancio, e il lancio non avveniva mai.
- **Rapporto di volo**: cartoline e replay dei voli notturni erano dipinti a giorno; sul prato d'atterraggio ricomparivano alberi che in volo non c'erano.
- **Enciclopedia**: nelle figure con una data il cielo restava a mezzogiorno.

## 8. Prove

- Missioni volate dal pilota automatico, con semi diversi: posare un uomo 14 su 14, paracadute 10 su 10, segnali 10 su 10, piccioni 10 su 10, manifestini con quattro aerei 13 su 13. Con vento da 17 m/s l'atterraggio può costare qualche pezzo.
- Sette prove automatiche in `engine/test/prove_spie.cpp`.

## 9. Che cosa manca

- L'SP.4 e gli altri aerei del dossier 10.
- Il bombardamento notturno c'è, con i biposto ([dossier 13](13_osservatore_lastre_retrovie.md), §5); mancano i bombardieri veri.
- Misure dei proiettori del fronte italiano.

## Fonti

- **F63** Wikipedia in inglese, *V603 Aquilae*: https://en.wikipedia.org/wiki/V603_Aquilae ; curve di luce: https://arxiv.org/pdf/1310.6802 , https://arxiv.org/pdf/1302.3245
- **F64** Bildarchiv Austria (Europeana), proiettore con apparecchio d'ascolto, 1° maggio 1918: https://www.europeana.eu/da/item/9200291/bildarchivaustria_at_Preview_4815898 ; altra fotografia, novembre 1918: https://mobicore.dissgea.unipd.it/s/WarWon/item/1362
- **F65** Air & Space Magazine, *The Last Bombing Run*: https://www.airspacemag.com/military-aviation/the-last-bombing-run-23434084/?c=y&page=1
- **F66** Papers Past, giornale neozelandese del 29 giugno 1918: https://paperspast.natlib.govt.nz/newspapers/MT19180629.2.9
