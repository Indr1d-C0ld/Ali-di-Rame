# 36. La linea che si muove

Scritto il 27/12/2026. Quarta tappa del piano della guerra a terra ([dossier 34](34_guerra_a_terra.md), [35](35_comandi.md)). Segni: **[F]** fonte, **[C]** calcolato, **[S]** stima dichiarata, **[M]** misurato nel gioco.

## 1. Che cosa c'era prima

La linea era il Piave, sempre. Le due battaglie si combattevano nei bollettini, ma sulla carta, nei voli e dove si atterrava il fronte restava fermo.

## 2. Che cosa dicono le fonti

**Giugno 1918**

| Giorno | Dato | Fonte |
|---|---|---|
| 15 | cadono Nervesa e le pendici nord-orientali del Montello; altri passaggi fra Fagarè e San Donà | [F] L1, L2 |
| 16 | testa di ponte di San Donà: circa 8 km per 4 | [F] L3 |
| 18 | la piena strappa i ponti; le teste fra Ponte di Piave e San Donà sono una sola, circa 20 km per 4 | [F] L3 |
| 19 | contrattacco italiano | [F] L1 |
| 20 | ordine di ripiegare; sul Montello erano stati presi 84 cannoni | [F] L1, L3 |
| 21, sera | Montello sgombrato, quasi senza che gli italiani se ne accorgano | [F] L3 |
| 22–23 | gli ultimi ripassano il fiume | [F] L1, L2 |

**Ottobre e novembre 1918**

| Giorno | Dato | Fonte |
|---|---|---|
| 24–26 ott. | si attacca sul Grappa; sul Piave la piena ferma tutto, tranne le isole | [F] L4 |
| 27 | teste di ponte a Pederobba, Sernaglia e Cimadolmo; nessun ponte a Nervesa | [F] L4, L5 |
| 28 | Valdobbiadene, la sera | [F] L4 |
| 29 | Susegana, Pieve di Soligo; al Monticano. Conegliano è incerta: qui è il 30 | [F] L4, L5 |
| 30 | Vittorio; passa anche la 3ª Armata (L5 dice il 29) | [F] L4 |
| 31 | Feltre (o il 1º), Sacile; si arriva alla Livenza | [F] L4 |
| 2 nov. | Portogruaro, il Tagliamento | [F] L4 |
| 4, ore 15 | cessa il fuoco | [F] L4 |

Fonti, lette il 27/12/2026, in parte attraverso riassunti automatici: le date discordi sono segnate. L1 [Battaglia del solstizio](https://it.wikipedia.org/wiki/Battaglia_del_solstizio), L2 [Second Battle of the Piave River](https://en.wikipedia.org/wiki/Second_Battle_of_the_Piave_River), L3 [Zweite Piaveschlacht](https://de.wikipedia.org/wiki/Zweite_Piaveschlacht), L4 [Battaglia di Vittorio Veneto](https://it.wikipedia.org/wiki/Battaglia_di_Vittorio_Veneto), L5 [Battle of Vittorio Veneto](https://en.wikipedia.org/wiki/Battle_of_Vittorio_Veneto). Non rispondevano: esercito.difesa.it, The Long, Long Trail, 1914-1918 Online.

## 3. Come funziona

`nucleo/linea.hpp`, `linea.cpp`. Il fiume della carta resta il righello. Ogni chilometro di linea ha un numero: di quanti metri, quel giorno, si combatte più in là. Zero ovunque vuol dire Piave.

- **La tabella vera** (`linea::vera`): per ogni giorno di battaglia, a che chilometro e di quanto. Viene dai paesi presi e lasciati, misurati sulla nostra carta [C]; le profondità senza fonte sono stime [S].
- **Destino storico**: si segue la tabella, con piccole differenze. Il 24 giugno è tutto a zero.
- **Destino aperto, giugno**: quanto si avanza dipende da granate di chi attacca, cannoni in piedi di chi si difende, passerelle. Finita la spinta comanda la fame: a digiuno si resiste due giorni, poi si ripassa il fiume, e al sesto non c'è più nessuno [S]. Chi mangia resta, anche settimane.
- **Destino aperto, ottobre**: si va più in fretta o più piano, mai indietro.

Un giorno, una linea: si decide all'alba.

## 4. Che cosa segue la linea

| Che cosa | Come |
|---|---|
| Batterie e depositi | travolti: più di metà dei cannoni si salva di notte, il resto è preso [S]; rimasti a più di 8 km, si portano avanti |
| Tiri | mai sui propri, anche dove la linea fa gomito |
| Tende, parchi, treni | spariscono dalla terra perduta; gli ospedali restano e cambiano padrone |
| Colonne e treni | non partono se la strada passa dal nemico |
| Palloni | su solo fra 1,8 e 14 km dietro la linea |
| Reparti | se il campo è a meno di 5 km dalla linea si va al più vicino sicuro; senza campi non si vola |
| Ordini di volo | un paese passato di mano lascia il posto al più vicino ancora dalla parte giusta; le colonne si ritirano |
| Atterraggi | conta la linea di quel giorno: sulla terra presa dai propri si è fra i propri |
| Terreno | buche fitte lungo la linea nuova, razzi di notte |
| Carte | terra presa a tratteggio, doppia riga nuova, campi abbandonati sbarrati: ordini, ginocchio, albo, rapporto, enciclopedia |
| Cronaca | i paesi che cambiano mano |

Si può volare fino al **1º novembre**, non più fino al 29 ottobre. Dal 2 la linea è quasi tutta fuori dalla nostra carta: in carriera si aspetta la fine.

## 5. Misure [M]

| Che cosa | Valore |
|---|---|
| Terra di qua dal Piave, 18 giugno, destino storico | 106 km², tre semi su tre |
| Lo stesso, destino aperto, senza nessuno che intervenga | 88–100 km², quattro semi |
| Ultimo giorno di qua dal fiume, destino aperto | 23 giugno due volte, 28 giugno, 7 luglio |
| Con una passerella spezzata al giorno | 22 o 23 giugno; terra per giorno dal 3 al 57 % in meno |
| Con 40 batterie italiane colpite al giorno | massimo 96–115 km²; due volte su quattro si resta fino al 7–8 luglio |
| Con 12 al giorno | quasi niente, salvo un seme che peggiora: è rumore |
| Pezzi austro-ungarici presi fra il 27 ottobre e il 4 novembre | circa 950, quasi tutti quelli in linea |
| Pezzi alleati presi in giugno | 18–28; quelli veri furono più di cento |
| Voli, scontri e perdite dell'anno, tre semi | nella fascia di prima |

I semi sono pochi: la direzione è quella attesa, la misura esatta no.

## 6. Che cosa manca, detto chiaro

- La linea cambia una volta al giorno. Il 15 giugno all'una del mattino è già quella della sera.
- Non c'è la striscia fra il vecchio e il nuovo Piave, che gli austro-ungarici tennero fino ai primi di luglio: la nostra carta ha la linea già sul Piave nuovo.
- Non si vedono fanti che avanzano né trincee nuove: solo buche, fuoco, razzi. Le trincee dipinte restano quelle sul fiume.
- Un campo abbandonato resta com'era, con le sue tende.
- Grappa e Altopiano in giugno non si muovono: ciò che si perse la mattina fu ripreso in un giorno o due.
- I pezzi presi in giugno sono meno del vero, perché nel gioco vicino al fiume ce ne sono meno.
- Oltre il Tagliamento la carta finisce.

## 7. Come si controlla

`prove -tc="linea*"`: cinque prove. Fuori dalle battaglie tutto misura come prima; il destino storico passa per i paesi giusti nei giorni giusti; nessuno resta dalla parte sbagliata; la testa di ponte dipende da chi interviene; gli ordini seguono la linea. Banchi: `linea`, `testa`, `fine`.
