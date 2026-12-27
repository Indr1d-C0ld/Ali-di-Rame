# 43. I ponti d'ottobre, la fanteria in marcia e la campagna di Vittorio Veneto

27 dicembre 2026. Per la revisione 1.3. Sigle: [F] fonte, [C] calcolato, [S] stima, [M] misurato nel gioco.

La cronologia viene dalla pagina di it.wikipedia sulla battaglia di Vittorio Veneto, letta in riassunto e non parola per parola: le ore sono [F] con questa riserva.

## 1. I ponti, giorno per giorno

| Giorno | Che cosa accadde |
|---|---|
| 24 ottobre | fiume in mezza piena dal 20; la 10ª Armata prende la Grave di Papadopoli; la corrente porta via più passerelle |
| 26 | passerelle nuove; traghetti dalle 21 |
| 27 | Pederobba passata alle 3, colpita alle 6, quasi demolita alle 9. Fontana del Buoro dall'1.30. Casa Biadene, gettato verso mezzanotte, distrutto alle 9.30. A Falzè le barche affondano. Nervesa distrutto mentre lo si costruisce. Salettuol passato alle 12.30. A sera sono di là circa 29 battaglioni |
| 28 | Pederobba rifatto prima dell'alba, colpito alle 9.15. Falliscono Vidor e Fontana del Buoro. Casa Biadene distrutto alle 7.30. Nervesa e Priula inservibili. Aerei e nuotatori riforniscono la testa di ponte di Sernaglia |
| 29 | la corrente cala, l'8ª Armata passa tutta; Conegliano alle 23 |
| 30 | la 3ª Armata passa a Salgareda, Romanziol, San Donà, Chiesanuova, Revedoli; Vittorio alle 15 |
| 31 | Feltre alle 17.30 |
| 4 novembre | alle 15 cessa il fuoco |

Il piano dell'8ª Armata prevedeva otto ponti fra Vidor e Nervesa e undici passerelle fra Onigo e la Priula.

**Non trovato**: velocità e profondità del fiume, tipo e lunghezza dei ponti, attacchi aerei austro-ungarici ai ponti. Nel gioco sono [S].

## 2. Nel gioco

- Tredici ponti con le loro ore di vita (`guerra.cpp`, tabella delle passerelle d'ottobre). Quelli gettati a metà si vedono gettati a metà.
- La fanteria è fatta di plotoni che marciano, si buttano nei fossi quando un aereo passa basso e poi si rialzano. Un plotone a terra non cammina: la colonna arriva tardi, o non arriva.
- Va all'assalto davanti alla linea, e passa i ponti in fila rada.

## 3. Il formato delle missioni, allargato

- `colonna` e `fanteria` fra le cose a terra, con `arriva`; vanno per le strade della carta (cammino più breve), dritte dove non ce ne sono.
- `rifornisci`: ceste di viveri. Quante ne porta ogni aereo è [S]: caccia 2, SVA 6, biposto 8, bombardiere 18. Che si lanciassero viveri è [F]; forma, peso e numero delle ceste no.
- `proteggi` con `cosa`: una cosa a terra che deve restare intera.
- La linea del fronte è quella vera del giorno anche nelle missioni scritte. Prima restava sul Piave.
- La data arriva al 4 novembre 1918.

## 4. Correzioni nate provandola

- **I biposto carichi davano la caccia.** Chi andava a bombardare, se vedeva un aereo, lasciava il compito e lo inseguiva con le bombe sotto. Ora tira dritto e spara chi siede dietro. Vale anche per il fronte vivo.
- **Bombardava solo il capo.** Nelle missioni scritte i gregari restavano in formazione. Ora ognuno porta le sue bombe.
- Un ponte si prende per il lungo: ci si mette in asse da 2,6 km e si corregge col vento. Chi passa senza sganciare rifà il giro una volta.
- Chi mira sbaglia, secondo la bravura [S]. Se nessuno disturba i bombardieri, in 6 prove su 6 semi il ponte cade 3 volte [M].

## 5. La campagna: sei missioni

| File | Giorno | Compito | Documentato | Nostro |
|---|---|---|---|---|
| `veneto_1_un_ponte_solo` | 27 ottobre | difendere il ponte di Fontana del Buoro | il ponte, il giorno | i biposto che lo attaccano |
| `veneto_2_l_occhio_di_susegana` | 28 ottobre, se riesce | bruciare un pallone che dirige il tiro | i ponti distrutti dal cannone | il pallone e dove sta |
| `veneto_2_il_pane_di_sernaglia` | 28 ottobre, se fallisce | tre ceste ai nostri tagliati fuori | i rifornimenti dal cielo | aereo, ore, numero di ceste |
| `veneto_3_la_strada_di_sacile` | 30 ottobre | fermare una colonna in ritirata | la ritirata, la linea | la colonna |
| `veneto_4_il_treno_di_pordenone` | 1 novembre | bombardare un treno, da soli, con lo SVA | la linea | il treno |
| `veneto_5_le_tre_del_pomeriggio` | 4 novembre | trovare i nostri ed essere in volo alle 15 | l'ora | tutto il resto |

Provate col pilota automatico [M]: ceste 3 su 3, colonna fermata 3 su 3, treno 4 su 4 con rientro, ultimo volo 3 su 3. Il pallone brucia 5 volte su 6 se nessuno lo difende; con i due Phönix di guardia l'automatico non ce l'ha mai fatta in 7 prove. A mano non è ancora stata provata da nessuno.

## La ritirata sulle strade

Dal 30 ottobre, di là dal Piave, ogni giorno marciano undici colonne che si ritirano e sette che inseguono, su strade vere della carta. Chi si ritira parte entro cinque chilometri dalla linea del giorno e va indietro di almeno due; nessun percorso attraversa la linea [S]. Prima i punti si cercavano sulla linea stessa: dove non passava una strada la colonna spariva, e certi giorni non ne restava nessuna. Se n'è accorta la prova sotto Wine, dove la linea avanza di poco diversa.
