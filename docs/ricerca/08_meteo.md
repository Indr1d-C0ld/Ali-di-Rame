# Il tempo sul Piave, novembre 1917 – novembre 1918

Raccolto il 24 dicembre 2026 per il simulatore. Serve a passare da un `Meteo` fermo per tutta la sortita a un tempo che cambia con il luogo, la stagione, l'ora e il giorno di calendario.

Legenda: **[F]** da fonte, con il numero M… dell'elenco in fondo. **[C]** calcolato, con la formula. **[S]** stima, da tarare. «Estratto» accanto a una fonte vuol dire che ne ho letto solo il brano mostrato dal motore di ricerca, non la pagina.

Quattro formule nei [C] sono di uso comune e non vengono da una pagina letta per questo lavoro: temperatura oraria (§2.2), tensione di vapore e base dei cumuli a 125 m per grado (§2.3), raffreddamento da vento (§5.2), posizione di sole e luna (§8).

Tutte le ore sono dell'Europa centrale (CET, UTC+1) salvo dove è scritto «legale».

## 0. In breve, per chi scrive il motore

1. **Il giorno storico si può ricostruire abbastanza bene.** I bollettini del Comando Supremo, i diari e il livello giornaliero del Piave a Zenson concordano quasi sempre (§3 e §4). Per i giorni scoperti si estrae un tipo di tempo dalla tabella del mese (§2.7).
2. **Mancano al `Meteo` attuale sei cose**: l'ora (ciclo diurno), la nebbia come strato basso con una cima, l'inversione, il fronte che arriva durante la sortita, il temporale come cella mobile, lo stato del suolo. Proposta in §9.
3. **Due preset hanno umidità e base delle nubi che non stanno insieme** (§6.3). Con 29 °C e umidità 0,75 i cumuli nascono a circa 600 m, non a 1500. Per avere la base a 1500 m serve un'umidità di 0,48.
4. **La grande piena del periodo è del 16–18 ottobre 1918**, non del 24–28. A Zenson il fiume segna 3,80 m il 18 e 1,45 m il 27 (§4).
5. **L'ora legale separa i due nemici.** Fra il 10 marzo e il 14 aprile 1918, e fra il 16 settembre e il 6 ottobre, gli orologi italiani sono avanti di un'ora su quelli austro-ungarici (§8).

## 1. Che cosa c'è oggi nel motore

| Campo o funzione | Oggi | Limite |
|---|---|---|
| `t0`, `umido` | un valore per sortita | nessun ciclo diurno; l'umidità non decide la base delle nubi |
| `aria(h)` | atmosfera standard spostata di `t0 − 15` | gradiente sempre 6,5 K/km: nessuna inversione, quindi niente nebbia o foschia intrappolata |
| `visibile` | un numero uguale a ogni quota | la nebbia di pianura ha una cima: sopra c'è il sole |
| `nubi`, `base` | uno strato spesso 700 m, attivo oltre 0,8 | i cumuli sparsi non danno riparo; nessuna seconda copertura alta |
| `vento_a(h)` | esponente 0,16; rotazione oraria di 25,8° fra 20 e 900 m [S] | uguale di giorno e di notte |
| `raffica` | scarto quadratico al suolo, calante con `exp(−h/500)` | le termiche fanno il contrario: il massimo è a circa un terzo dello strato rimescolato |
| `pioggia` | mm/h | non c'è neve, grandine, né accumulo a terra |
| `ora` | 7 di regola | non è dichiarato se sia CET o legale |

## 2. Climatologia

### 2.1 Temperatura, pioggia, nebbia: Treviso Sant'Angelo, 1971–2000 [F M1]

| Mese | T max | T min | Giorni di gelo | Pioggia mm | Giorni di pioggia | mm per giorno piovoso [C] | Giorni di nebbia | Umidità media % |
|---|---|---|---|---|---|---|---|---|
| Gen | 7,2 | −0,8 | 20 | 56 | 6 | 9 | 14 | 79 |
| Feb | 9,8 | 0,3 | 15 | 57 | 5 | 11 | 10 | 74 |
| Mar | 13,7 | 3,7 | 5 | 57 | 6 | 10 | 6 | 71 |
| Apr | 17,4 | 7,4 | 0 | 73 | 9 | 8 | 3 | 71 |
| Mag | 22,7 | 12,2 | 0 | 81 | 9 | 9 | 2 | 70 |
| Giu | 26,0 | 15,6 | 0 | 104 | 9 | 12 | 1 | 71 |
| Lug | 28,7 | 17,8 | 0 | 67 | 7 | 10 | 1 | 70 |
| Ago | 28,7 | 17,5 | 0 | 76 | 7 | 11 | 1 | 70 |
| Set | 24,5 | 13,7 | 0 | 87 | 6 | 15 | 4 | 73 |
| Ott | 18,8 | 8,9 | 0 | 92 | 7 | 13 | 9 | 77 |
| Nov | 12,4 | 3,6 | 6 | 78 | 7 | 11 | 11 | 79 |
| Dic | 7,9 | 0,0 | 16 | 65 | 6 | 11 | 11 | 81 |

Anno: 894 mm, 84 giorni di pioggia, 62 di gelo, 73 di nebbia.

Altre stazioni, per correggere verso la costa o l'interno:

- **Treviso 1961–1990** [F M1]: gennaio 6,5/−1,2 °C, luglio 28,4/17,5; estremi −14,2 (gennaio 1985) e 36,2 °C. Nuvolosità in ottavi da gennaio a dicembre: 4,7 4,3 4,5 4,6 4,3 4,0 3,2 3,1 3,4 3,7 4,5 4,5.
- **Istrana 1971–2000** [F M2]: gennaio 7,2/−1,4; luglio 29,4/17,4; 896 mm, 89 giorni di pioggia; nebbia 12 8 5 3 2 1 0 0 3 7 8 10 giorni; minimo storico −16,6 (febbraio 1956).
- **Venezia Tessera 1971–2000** [F M3]: gennaio 6,6/−0,1; luglio 27,7/18,3; nebbia 13 8 5 4 1 1 1 1 3 6 8 10 giorni. Ore di sole al giorno (1961–90): 2,6 3,8 4,6 5,8 7,4 8,1 9,3 8,3 6,6 4,9 2,9 2,5. Pressione media al mare: 1017 1015 1015 1013 1014 1014 1015 1014 1017 1018 1017 1017 hPa.
- **Provincia di Venezia** [F M4]: da circa 700 mm l'anno a sud a oltre 1100 a nord-est.

**Quanto è diverso il 1917–18.** Non ho trovato la serie del periodo. La stazione di Istrana dà medie annue di 11,9–13,1 °C nel 1973–1992 e di 14–15,6 °C dopo il 2003 [F M5]. Per il 1917–18 conviene quindi partire dalla colonna 1961–1990 e non dai valori recenti. Un ulteriore scarto di −0,5 °C è plausibile [S].

**Neve in pianura.** A Istrana 0–11 giorni l'anno nel 1973–1992 [F M5]. A Padova 1613 giorni di neve fra il 1774 e il 2023 [F M6], cioè 6,5 l'anno [C: 1613/250]; la temperatura media di quei giorni è 1,2 ± 2,6 °C [F M6]. Regola semplice: la pioggia diventa neve al suolo quando `t0 < 1,5 °C`, mista fra 1,5 e 3 [S, appoggiata a M6].

### 2.2 Temperatura ora per ora [C]

Di giorno `T(h) = Tn + (Tx − Tn)·sin(π (h − alba) / (2 (14,5 − alba)))`, fino al tramonto. Di notte decadimento esponenziale verso la minima, con costante pari a un terzo della notte. La minima cade all'alba, la massima alle 14:30. Forma classica (seno di giorno, esponenziale di notte), con i dati di §2.1. Vale per un giorno medio.

| Mese | 0 | 3 | 6 | 8 | 10 | 12 | 14 | 16 | 18 | 20 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Gen | 0,6 | −0,2 | −0,6 | −0,5 | 3,1 | 5,9 | 7,1 | 6,7 | 4,5 | 2,7 | 1,4 |
| Feb | 1,8 | 0,9 | 0,4 | 1,8 | 5,6 | 8,4 | 9,7 | 9,3 | 7,1 | 4,5 | 2,9 |
| Mar | 5,2 | 4,2 | 3,7 | 6,7 | 10,1 | 12,5 | 13,7 | 13,3 | 11,5 | 8,4 | 6,4 |
| Apr | 8,8 | 7,8 | 8,4 | 11,7 | 14,5 | 16,5 | 17,4 | 17,1 | 15,6 | 12,6 | 10,2 |
| Mag | 13,6 | 12,5 | 14,4 | 17,5 | 20,1 | 21,9 | 22,7 | 22,4 | 21,1 | 18,4 | 15,2 |
| Giu | 17,0 | 15,8 | 18,2 | 21,2 | 23,6 | 25,2 | 26,0 | 25,7 | 24,5 | 22,5 | 18,8 |
| Lug | 19,3 | 18,1 | 20,2 | 23,4 | 26,1 | 27,9 | 28,7 | 28,4 | 27,1 | 24,8 | 21,1 |
| Ago | 19,0 | 17,9 | 19,1 | 22,7 | 25,6 | 27,7 | 28,7 | 28,3 | 26,8 | 23,7 | 20,7 |
| Set | 15,3 | 14,2 | 14,1 | 17,9 | 21,1 | 23,4 | 24,5 | 24,1 | 22,4 | 19,0 | 16,6 |
| Ott | 10,4 | 9,4 | 8,9 | 11,9 | 15,2 | 17,6 | 18,8 | 18,4 | 16,2 | 13,3 | 11,5 |
| Nov | 5,0 | 4,2 | 3,7 | 5,2 | 8,6 | 11,2 | 12,3 | 12,0 | 9,5 | 7,3 | 5,9 |
| Dic | 1,3 | 0,6 | 0,2 | 0,5 | 4,0 | 6,6 | 7,8 | 7,4 | 5,1 | 3,4 | 2,1 |

L'escursione va moltiplicata per circa 0,4 con cielo coperto, 0,25 con pioggia, 1,3 con cielo sereno e aria secca [S].

### 2.3 Umidità, base dei cumuli, zero termico [C]

Dalla media di umidità e di temperatura si ricava la tensione di vapore `e = UR·mean(es(T))`, con `es = 6,112·exp(17,62 T/(243,12 + T))` hPa. La rugiada `Td` resta costante nel giorno. L'umidità all'ora h è `e/es(T(h))`, fermata a 1. La base dei cumuli è `125·(T − Td)` metri.

| Mese | Td °C | UR alle 14 % | Base cumuli alle 14, m | Zero termico medio, m | T a 3000 m | T a 5000 m |
|---|---|---|---|---|---|---|
| Gen | −0,5 | 58 | 960 | 400 | −17 | −30 |
| Feb | 0,6 | 53 | 1150 | 700 | −15 | −28 |
| Mar | 3,7 | 51 | 1250 | 1300 | −11 | −24 |
| Apr | 7,6 | 53 | 1200 | 1900 | −7 | −20 |
| Mag | 12,5 | 53 | 1250 | 2700 | −2 | −15 |
| Giu | 16,1 | 54 | 1250 | 3300 | 2 | −11 |
| Lug | 18,2 | 53 | 1300 | 3600 | 4 | −9 |
| Ago | 17,8 | 52 | 1350 | 3550 | 4 | −9 |
| Set | 14,4 | 53 | 1250 | 2900 | −1 | −14 |
| Ott | 9,8 | 56 | 1100 | 2050 | −6 | −19 |
| Nov | 4,3 | 58 | 1000 | 1150 | −12 | −25 |
| Dic | 0,6 | 60 | 900 | 500 | −16 | −29 |

Zero termico e temperature in quota vengono da `T media / 6,5 K/km`. D'inverno sono **troppo basse**: con l'inversione il gelo di pianura non sale, e a 1000–1500 m può fare più caldo che a terra. Dalton registra a oltre 1100 m, a gennaio 1918, −24 °C alle 9 e +9 °C a mezzogiorno [F M7]. Per l'inverno anticiclonico propongo zero termico a 1500–2500 m con inversione nei primi 300–600 m [S]. **Non ho trovato una climatologia mensile dello zero termico** (radiosondaggi di Udine o San Pietro Capofiume).

Riferimento singolo: ad aprile l'aria calda porta di solito lo zero a 2700 m, e i 4300 m di Udine Rivolto nell'aprile 2024 sono stati eccezionali [F M8, estratto].

### 2.4 Vento

**Regimi** [F M4, salvo altra nota]:

| Regime | Quando | Direzione | Caratteri |
|---|---|---|---|
| Brezza di mare | primavera ed estate, massimo nel pomeriggio | SE | verso l'interno arriva indebolita |
| Brezza di notte | notte | NE, parallela alla costa | scala Alpi–Adriatico |
| Bora chiara | alta pressione sull'Europa centro-orientale | NE | secca, cielo limpido |
| Bora scura | bassa pressione sull'Adriatico | ENE | umida, pioggia o neve |
| Scirocco | bassa sull'alto Tirreno | nel Veneto orientale arriva a terra da E | pioggia estesa, più forte sulle Prealpi; acqua alta che frena lo sbocco dei fiumi |
| Föhn | corrente da N oltre le Alpi | N, incanalato nelle valli | caldo e secco |
| Calma o vento debole | la condizione più comune all'interno, soprattutto d'inverno | – | inversione, nebbia |

**Raffica massima dell'anno** in stazioni della provincia, 1994–2002 [F M4]: Portogruaro 19,9 m/s, Treporti 20,5, Valle Averto 21,8, Rosolina 23,1, Gesia 26,6. Cade di solito fra giugno e luglio (temporali) o fra settembre e dicembre (bora, scirocco). Un vento oltre 25 m/s in pianura è quindi un evento raro.

**Bora in generale**: burrasca circa 1 giorno al mese o meno d'estate e fino a 6 al mese d'inverno sull'Adriatico; durata continua media 12 ore, a volte due giorni [F M9, estratto]. Sono numeri dell'Adriatico, non di Treviso: in pianura vanno ridotti, circa a metà per velocità [S].

**Contraddizione sulla velocità media a Istrana.** Le normali 1961–1990 danno NE dominante in tutti i mesi e 3,0–3,4 m/s [F M2]. Le medie annue pubblicate da Tutiempo danno 0,7–1,2 m/s nel 1973–1988 e 1,7–2,3 m/s dal 1990 [F M5]. Il testo dell'ARPAV, che parla di calme e venti deboli prevalenti, sta con la seconda. Forse le normali escludono le calme, ma non l'ho potuto verificare. Per il gioco: mediana 1,5–2 m/s nei giorni senza regime organizzato [S].

**Distribuzione**: Weibull con forma α = 2, `P(M) = (α ΔM M^(α−1)/Mo^α)·exp(−(M/Mo)^α)` [F M10]; con media 2 m/s si ha `Mo = 2,26` [C: media = 0,886 Mo].

**Brezza di mare** [F M10]: 1–10 m/s sulla costa, di solito 6; profonda 0,5–1 km; il fronte avanza di 20–60 km nell'entroterra; serve una differenza terra–mare di almeno 5 °C. Velocità del fronte `V = 0,62·sqrt(g·Δθ·d/T)`, vento dietro il fronte `1,15·V`. Con Δθ = 4 K e d = 500 m: 5,1 e 5,8 m/s [C]. Partendo dalla costa alle 10, il fronte è a 20 km dal mare dopo circa 1 ora e a 45 km (Montello) dopo 2 ore e mezza [C]. In pratica: a San Donà verso le 11, al Montello fra le 12:30 e le 14, più debole [S].

**Brezza di valle, gola del Piave.** Nessuno studio trovato su Quero, Fener, Feltre. Il paragone misurato è la valle dell'Adige [F M11]: vento a salire dalle 11 circa alle 23 circa, fino a 5 m/s al suolo e 5–6 m/s fino a 1500 m sul fondovalle; di notte vento a scendere sotto 2 m/s al suolo, 2 m/s fra 400 e 800 m. Il vento di discesa lungo un pendio è 3–8 m/s in uno strato di 10–100 m; attraverso una stretta si sono visti 5–25 m/s [F M10]. Proposta per la stretta di Quero [S]: da mezzogiorno alle 20 vento da S 4–6 m/s; di notte da N 2–4 m/s allo sbocco, fino a 8 nei giorni di alta pressione serena.

### 2.5 Nebbia e foschia

- Stagione: da ottobre a marzo, con visibilità sotto 1 km. Lo strato arriva a circa 200–300 m. Di solito si scioglie nelle ore centrali, a volte resta tutto il giorno [F M4].
- Ora: d'inverno il massimo è alle 5–6 (circa il 12% dei giorni) e il minimo alle 14 (sotto l'1%); in autunno massimo 6% alle 6; in primavera 2%. Misure del 2009–2024 vicino a Padova [F M12].
- Durata: oltre 8 ore in media a dicembre e gennaio, circa metà a maggio e settembre [F M12].
- Allora era più frequente: Istrana ha 41–92 giorni l'anno nel 1973–1992, tipico 62 [F M5]. Nei primi anni della serie 1917–1954 Padova supera Venezia di circa 6 giorni l'anno e Treviso la supera di circa 10; Rovigo arriva a 152 giorni [F M12]. I valori del 1917 e 1918 stanno solo in un grafico (figura 4 di M12) che non ho potuto leggere.
- Le percentuali per ora di M12 vanno quindi moltiplicate per circa 1,5–2,5 per il 1917–18 [S].

**Quando si scioglie** [C con ipotesi S]. Energia per scaldare e asciugare lo strato: `E = ρ cp h ΔT + L·q·h`. Con h = 200 m, ΔT = 3 K, acqua 0,2 g/m³ si ha 0,82 MJ/m². Il tempo è `E/H`:

| Strato | Dicembre (H ≈ 40 W/m²) | Febbraio (80) | Marzo (150) | Aprile–settembre (250) |
|---|---|---|---|---|
| 100 m, ΔT 2 K | 2,0 h | 1,0 h | 0,5 h | 0,3 h |
| 200 m, ΔT 3 K | 5,7 h | 2,9 h | 1,5 h | 0,9 h |
| 300 m, ΔT 4 K | 11,6 h: resta tutto il giorno | 5,8 h | 3,1 h | 1,9 h |

Torna con le testimonianze: il 16 giugno 1918 la nebbia al suolo si alza verso le 9 [F M13]; a dicembre può durare l'intera giornata [F M4].

### 2.6 Temporali

- Istrana, 1973–1992: 38–67 giorni di temporale l'anno, tipico 50; grandine 0–4 giorni [F M5].
- Nel Nord-Est i fulmini hanno il massimo fra le 17 e le 18 CET e il minimo fra le 9 e le 11. Salgono in circa 6 ore e calano in circa 14 [F M14].
- Da mezzogiorno alle 18 UTC l'attività sta sulle Prealpi; la sera scende ai piedi dei monti; fra mezzanotte e le 6 è sul mare e sulla costa [F M14].
- Uno studio sul Friuli trova invece **due massimi**, verso le 14 e le 20 solari, e mesi diversi per zona: luglio per Alpi e Prealpi, luglio–agosto per la pianura, da giugno a settembre per la costa [F M15].
- I più forti vengono quando aria fredda da nord scavalca le Alpi, spesso con grandine; le trombe d'aria non sono rare [F M4].
- Una cella isolata dura 20–30 minuti [F M16].

### 2.7 Tabella dei tipi di tempo per mese

Giorni al mese, per estrarre il tempo quando la storia tace. I giorni di pioggia e di nebbia vengono da §2.1; la ripartizione fra i tipi è **[S]**.

| Tipo | Gen | Feb | Mar | Apr | Mag | Giu | Lug | Ago | Set | Ott | Nov | Dic |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 Alta con nebbia o foschia | 13 | 9 | 5 | 2 | 1 | 0 | 0 | 0 | 3 | 9 | 11 | 12 |
| 2 Sereno, vento debole | 5 | 6 | 7 | 6 | 6 | 5 | 6 | 7 | 9 | 7 | 5 | 6 |
| 3 Bora chiara o tramontana | 5 | 5 | 5 | 3 | 1 | 1 | 1 | 1 | 2 | 3 | 4 | 5 |
| 4 Nuvole variabili, cumuli | 1 | 2 | 7 | 9 | 11 | 9 | 7 | 6 | 7 | 4 | 2 | 1 |
| 5 Afa con brezza di mare | 0 | 0 | 0 | 0 | 2 | 5 | 9 | 9 | 2 | 0 | 0 | 0 |
| 6 Temporale | 0 | 0 | 0 | 2 | 5 | 6 | 6 | 6 | 3 | 1 | 0 | 0 |
| 7 Pioggia lunga da scirocco o fronte caldo | 3 | 3 | 4 | 6 | 4 | 3 | 1 | 1 | 3 | 5 | 6 | 4 |
| 8 Bora scura, pioggia o neve | 3 | 2 | 2 | 1 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | 2 |
| 9 Föhn | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |

**Ordine dei giorni.** Cavara, giornalista e pilota di idrovolanti nel 1917–18, descrive così l'Adriatico dopo il maltempo: primo giorno vento forte, secondo mare mosso, terzo calma piatta, quarto foschia, quinto nubi, sesto pioggia [F M17, p. 117]. È una catena già pronta per l'estrazione: 3 → 2 → 2 → 1 (o 5) → 4 → 7 → 3. Persistenza di un tipo da un giorno all'altro circa 0,5, che sale a 0,7 per l'alta con nebbia [S].

I 50 giorni di temporale di §2.6 contano ogni tuono sentito dalla stazione; i 29 della riga 6 sono quelli in cui il temporale passa sopra. Gli altri cadono nei tipi 4 e 5 come celle lontane sulle Prealpi [S].

## 3. Il tempo giorno per giorno

Il «Bollettino» è quello del Comando Supremo stampato nella Gazzetta Ufficiale [F M18]; la data è quella del giorno di cui parla, non della stampa. L'ultima colonna propone il tipo di §2.7 [S]; «?» dove la fonte non basta.

### 3.1 Ottobre – novembre 1917

| Giorno | Che cosa si sa | Fonte | Tipo |
|---|---|---|---|
| 24 ott | Pioggia forte tutto il giorno sul Carso, notte di vento; a Saga e sull'alto Isonzo nebbia fitta che annulla il tiro di sbarramento | M7, M18, M55 | 7 |
| 25 ott | Bello, piuttosto soleggiato; notte di luna chiara, nebbia fitta lungo il fiume, freddo umido | M7 | 2 |
| 27 ott | Sole, aerei italiani attivi; nella notte pioggia a dirotto | M7 | 2 → 7 |
| 28 ott | Pioggia, vento forte, rovescio nel pomeriggio | M7 | 7 |
| 30 ott | Pioggia continua e freddo al mattino; prima notte serena con luna | M7 | 7 → 2 |
| 31 ott | Pomeriggio freddo e bagnato a Treviso | M7 | 7 |
| 2 nov | Sole a Carbonera, si vedono le Alpi | M7 | 3 o 2 |
| 12 nov | Aerei italiani attaccano «malgrado le avverse condizioni atmosferiche» | M18 | 7 o 4 |
| 9, 11, 15, 17, 18 nov | I bollettini non parlano del tempo | M18 | ? |

Nel ricordo generale della ritirata Dalton parla di sole splendido dopo i primi tre giorni; il suo stesso diario segna pioggia il 28, il 30 e il 31. Vale il diario.

### 3.2 Dicembre 1917 – marzo 1918

| Giorno | Che cosa si sa | Fonte | Tipo |
|---|---|---|---|
| 15–16 dic | Bello, poi limpido e freddo verso Bassano; il limite della neve risale sulle Prealpi | M7 | 2 |
| 21 dic | Condizioni avverse e nebbia su Asolone e altopiano | M18 | 8 o 7 |
| 23 dic | Molta neve sopra Marostica | M7 | 8 |
| 24 dic | Temperatura rigidissima e neve sull'altopiano di Asiago | M18 | 8 → 3 |
| 26 dic | Circa 25 aerei nemici arrivano su un campo a ovest di Treviso favoriti dalla foschia (allarme verso le 9); altri 8 verso le 12:30 su Montebelluna | M18, M54 | 1 |
| 27 dic | Linee telegrafiche e telefoniche interrotte dal maltempo in varie parti d'Italia | M18 | 8 altrove |
| 28–30 dic | Incursioni notturne su Padova, luna piena il 28 | M18, §8 | 2 |
| 5–6 gen | Attività aerea intensa di giorno e di notte | M18 | 2 |
| 7 gen | Neve a Marostica, molta nella notte; strade gelate | M7 | 8 |
| 8–14 gen | Sereno e freddo; oltre i 1100 m −10 °C a mezzogiorno, poi −24 alle 9 e +9 a mezzogiorno | M7 | 2 |
| 15 gen | Disgelo sull'altopiano | M7 | 7 o 9 |
| 24–27 gen | Neve al ginocchio in quota, sera limpida con luna; il tempo migliora e il volo riprende, anche di notte su Treviso e Mestre | M7, M18 | 2 |
| 2–3 feb | Bel tempo, 8 aerei nemici abbattuti | M18 | 2 |
| 15 feb | Maltempo, attività minima in montagna | M18 | 8 |
| 1–2 mar | Maltempo su tutto il fronte, poi attività aerea limitata | M18 | 7 |
| 8 o 9 mar | Bombardamento a NE di Oderzo «malgrado» il tempo avverso | M18 | 4 o 7 |
| 30–31 mar | Molti combattimenti | M18 | 2 o 4 |

A marzo 1918 Barker, con il motore fermo, atterra in una spessa nebbia al suolo vicino a un comando francese e si ribalta [F M19, estratto]. Un dispaccio da Roma di dicembre 1917 dice che la neve in montagna era attesa con ansia e stava cominciando [F M20, estratto]: l'inizio dell'inverno fu quindi povero di neve sul Grappa, il contrario del 1916–17.

### 3.3 Aprile – settembre 1918

| Giorno | Che cosa si sa | Fonte | Tipo |
|---|---|---|---|
| 1–2, 10–11, 14–16, 19–23, 28–30 apr | Pioggia o fusione, dedotte dalle onde del fiume | [C] §4 | 7 o 6 |
| circa 20 apr | Reparti nemici lasciano le Grave di Papadopoli per la piena | M18 | 7 |
| aprile | Neve ancora spessa e frequente sull'altopiano, nebbia che si apre di colpo | M7 | – |
| 4–5 mag | Attività aerea intensa | M18 | 2 o 4 |
| 10, 15, 18–23 mag | Fiume alto e onde piccole: rovesci e fusione | [C] §4 | 6 o 4 |
| fine maggio | Cielo azzurro e sole; il fiume cala fino al minimo di giugno | M7, §4 | 2 |
| 12 giu | Volo limitato dal maltempo | M18 | 7 |
| giorni prima del 15 giu | Nebbia fitta sull'altopiano; per diversi giorni i britannici non volano | M7, M18 | 7 |
| 15 giu | Tempo cattivo salvo le prime ore; foschia bassa sui monti; gli italiani volano lo stesso. Nel gioco guasta verso le 10 solari [S]: Baracca ha vittorie alle 12.30 e alle 12.45 (dossier 09) | M18, M13 | 7 |
| 16 giu | Nebbia al suolo all'alba, si alza verso le 9 | M13 | 1 → 4 |
| 17 giu | Nubi basse e pioggia dirotta | M13, M18 | 7 |
| 18 giu | Ponti portati via, solo due ancora utilizzabili | M13, M18 | 7 → 4 |
| 19 giu | Bello per i britannici | M18 | 4 |
| 20 giu | Pioggia violenta al mattino; 11 aerei nemici abbattuti | M18 | 6 |
| 21 giu | Sole, attacco con il sole alle spalle verso le 9 | M13 | 4 |
| 22–23 giu | Ritirata austro-ungarica nella notte; fiume di nuovo guadabile secondo il commento italiano | M18 | ? |
| 16 lug | Verso le 9 il sole acceca un pilota italiano, che abbatte per errore il maggiore Vaucour | M13 | 2 |
| 2 ago | Primo tentativo su Vienna fallito per la nebbia su pianura e Alpi | M21 | 1 |
| 7–8 ago | Onda del fiume a 1,75 m; l'8 il vento contrario ferma il secondo tentativo | §4, M21 | 6 → 3 |
| 9 ago | Partenza alle 5:30 (il bollettino: 5:50), sereno; temporali oltre la Carinzia; Vienna limpida alle 9:20; ritorno alle 12:40 | M21, M18 | 2 |
| 14–21 ago | Bellissimo, caldo, velato di foschia (Garda) | M7 | 5 |
| settembre | Il maltempo sul Nord Italia riduce i combattimenti | M13 | 7 |

### 3.4 Ottobre – novembre 1918

| Giorno | Che cosa si sa | Fonte | Tipo |
|---|---|---|---|
| seconda settimana di ott | Un pomeriggio limpidissimo a Mestre | M7 | 3 |
| 15 ott | Il maltempo ostacola l'artiglieria | M18 | 7 |
| 16 ott | Pioggia dirotta sull'altopiano; piena | M18, §4 | 7 |
| 18 ott | Massimo del periodo a Zenson, 3,80 m | §4 | 7 |
| 22–23 ott | Aerei attivi | M18 | 4 |
| 24 ott | Pioggia forte e nebbia dalla notte; sul Grappa pioggia dirotta e nessun volo possibile | M22, M18 | 7 |
| 25–26 ott | Britannici e francesi volano nonostante nebbia e pioggia; la sera del 26 vento forte | M18, M23 | 7 |
| 27 ott | Piove dalle 23:30 circa fino all'attacco delle 6:45, poi smette; grande attività, 10 aerei abbattuti; ai guadi acqua al petto | M23, M18 | 7 → 4 |
| 28 ott | «Vento umido» a Tezze; con il 29, 20 t di bombe | M7, M18 | 4 |
| 29 ott | Mezz'ora di pioviggine al mattino, poi niente pioggia fin verso metà novembre | M23 | 2 |
| 31 ott – 1 nov | Attività intensa con visibilità sfavorevole | M18 | 1 |
| 2 nov | Notte stellata, da inverno | M7 | 2 |

## 4. Il Piave

**Livello giornaliero a Zenson, 1918, in metri all'idrometro.** I dati vengono dal Bollettino mensile dell'Ufficio idrografico del Magistrato alle Acque, riprodotti in un grafico di una tesi dell'Università di Padova [F M24]. I numeri li ho letti dalla curva vettoriale [C]: errore di data sotto 0,02 giorni, di livello circa 0,02 m [S]. Nella tabella c'è un valore per giorno, in ordine; fra parentesi i giorni coperti quando la decade non è intera.

| Mese | Giorni 1–10 | 11–20 | 21–31 |
|---|---|---|---|
| mar | – | (14–20) 0,68 0,60 0,55 0,52 0,52 0,48 0,46 | 0,26 0,45 0,50 0,38 0,38 0,42 0,48 0,42 0,44 0,35 0,45 |
| apr | 0,55 0,80 0,60 0,53 0,54 0,42 0,40 0,50 0,40 0,89 | 2,08 1,02 0,75 0,85 1,40 1,58 1,45 1,20 2,05 1,48 | 1,80 1,80 1,95 1,80 1,45 1,30 1,35 1,62 1,88 1,93 |
| mag | 1,75 1,65 1,58 1,48 1,45 1,50 1,65 1,85 1,55 1,80 | 1,70 1,55 1,69 1,62 1,97 1,92 1,83 1,85 1,95 1,82 | 1,87 1,90 1,65 1,60 0,90 0,90 0,80 0,82 0,65 0,52 0,36 |
| giu | 0,33 0,18 0,11 0,09 0,14 0,15 0,13 0,08 0,07 0,10 | (11–14) 0,07 0,15 0,25 0,42 | – |
| lug | – | – | 0,72 0,98 0,98 0,92 0,89 1,00 1,03 1,02 1,01 0,98 0,90 |
| ago | 0,93 0,91 0,90 0,97 0,95 0,93 1,25 1,75 1,65 1,05 | 0,90 0,90 0,89 0,84 0,85 0,84 0,81 0,81 0,79 0,79 | 0,79 0,77 0,78 0,77 0,76 0,87 0,83 0,82 0,75 0,90 0,87 |
| set | 0,76 0,78 0,76 0,79 0,80 0,80 0,81 0,80 0,86 0,83 | 0,83 0,80 0,79 0,77 0,79 0,78 0,77 0,77 0,77 0,77 | 0,78 0,79 0,77 0,88 1,07 1,28 1,19 1,16 1,20 1,05 |
| ott | 1,16 1,50 2,15 1,60 1,27 1,14 1,14 1,14 1,22 1,30 | 1,34 1,37 1,32 1,40 2,10 3,65 3,20 3,80 3,54 3,00 | 2,53 2,13 1,90 1,60 1,70 1,65 1,45 1,35 1,25 1,18 1,12 |

Tra il 15 giugno e il 20 luglio l'idrometro era sulla linea del fuoco e mancano i dati.

**Che cosa ne esce** [C]:

- Il minimo è fra il 3 e l'11 giugno, 0,07–0,15 m. Il 14 giugno è già a 0,42: **la salita comincia prima della battaglia**.
- Maggio resta fra 1,45 e 1,97 m fino al 24, per la neve che fonde; poi cade di oltre un metro in una settimana.
- L'8 agosto, vigilia del volo su Vienna, c'è un'onda di 1,75 m che sparisce in tre giorni.
- L'autunno del 1918 ha tre massimi: 3 ottobre 2,15; 16 ottobre 3,65; 18 ottobre 3,80 m.
- La salita più rapida è 1,55 m in un giorno (15–16 ottobre).
- La discesa: l'eccesso sul livello di base si dimezza in circa 1 giorno dopo le onde piccole (11–13 aprile, 8–11 agosto) e in 2,5–3 giorni dopo la grande piena di ottobre.

**Modello proposto** [S, scelto a occhio sulla serie, non ancora provato contro di essa]: `z = z_base(mese) + eccesso`; `eccesso` si dimezza ogni 1 giorno (3 se superava 2 m); ogni giorno di pioggia estesa sul bacino aggiunge con un giorno di ritardo 0,02 m per mm con suolo asciutto e 0,05 con suolo saturo.

**Corrente e alveo** [F M23]: letto largo circa 2,4 km, sei o più canali; circa 16 km/h (4,5 m/s) in piena, circa 5,6 km/h (1,6 m/s) con il livello estivo.

**Il 15–24 giugno**, senza misure, si ricostruisce così [S]: 0,4 m il 14, 1,0 il 16, massimo 1,8–2,5 il 18, 1,2 il 20, 0,7 il 23. Il giorno del massimo, il 18, viene da M25; il ritorno in magra per il 23 dal commento italiano in M18.

**Guadi** [S, da un solo punto]: il 27 ottobre, con 1,45 m a Zenson, l'acqua arrivava al petto. Quindi profondità al guado ≈ livello a Zenson − 0,1 m: sotto 0,6 m si passa a piedi, oltre 1,5 m no.

## 5. Il tempo e il volo di allora

### 5.1 Vento, pioggia, nubi

| Dato | Fonte |
|---|---|
| Un tempo una brezza di 10 miglia l'ora (4,5 m/s) teneva a terra gli aerei; nel 1917 si vola con burrasca. Un ponente di circa 50 mph (22 m/s) rende il ritorno lentissimo e pericoloso | M26, cap. V |
| Al deposito, con 50 mph al suolo, un pilota da caccia aspetta dalle 9 alle 16 e poi parte: sbalzi di circa 30 m in su e in giù, neve che toglie la vista | M26, cap. IX |
| Vento in quota di 60 mph (27 m/s): andata faticosa, ritorno a circa 150 mph sul terreno | M27, cap. VI |
| Scuola: d'estate il lavoro finisce spesso alle 8:30 per il vento | M28 |
| Il temporale o la pioggia non fermano la caccia italiana | M17, pp. 161–188 |
| Il maltempo ferma o limita però reparti interi: 12 giugno, 24 ottobre 1918 | M18 |
| Nebbia sotto i 100–120 m e pioggia sospendono le pattuglie; volo rasente a 2–3 m dal mare per uscire dalla nebbia del Po | M28, M17 p. 107–134 |
| A Cambrai, 20 novembre 1917, nebbia al suolo: volo difficilissimo; dopo le 9 «assolutamente impossibile» per un po' | M29 |
| Dentro la nube si vede a uno o due metri, la bussola ruota e inganna; Bishop vi perde il controllo e cade in vite | M27 cap. VI, M26 cap. XII |

Non ho trovato un regolamento con limiti scritti di vento o di plafond. Soglie proposte **[S]**, da applicare anche all'IA e ai comandi:

| Attività | Vento al suolo | Raffica | Plafond minimo | Visibilità minima |
|---|---|---|---|---|
| Scuola | 5 m/s | poca | 600 m | 5 km |
| Fotografia | 12 | media | sopra la quota di lavoro, o cielo sotto 3/8 | 10 km, 2–3 ore intorno a mezzogiorno d'inverno |
| Regolazione del tiro | 14 | media | 900 m | 6 km |
| Pallone Parseval | 18 (65 km/h) [F M30] | – | quota di lavoro + 250 m | 8 km |
| Pallone Caquot | 18 di lavoro; tenuta fino a 35 (125 km/h, tipo M) [F M31] | – | come sopra | 8 km |
| Caccia, pattuglia | 15 | forte | 400 m | 2 km |
| Attacco a terra, allarme | 18 | forte | 120–150 m | 800 m |
| Bombardamento notturno | 10 | poca | 1500 m, luna oltre metà | 6 km |

Oltre il limite non si vieta: cresce la probabilità di rinvio, di ribaltamento e di perdersi. A 20–22 m/s un caccia leggero ha quasi la velocità di stallo contro vento e a terra servono uomini alle ali [S].

### 5.2 Freddo

- In una traversata con la stagione «fredda ancora», due aviatori italiani scendono con il **naso congelato dopo venti minuti a 3600 m**. L'autore giudica che un'ora a 4000 m minacci l'equipaggio di congelamento [F M17, p. 124].
- Un pilota canadese ha naso e viso congelati pur portando gli occhiali di dotazione [F M32]. Il rimedio era grasso di balena sul viso, e a volte una maschera di pelle [F M33; M34, estratto].
- A 2000 m dopo un'ora, ad agosto, i piedi sono gelati; a 4000–4500 m a dicembre il freddo è atroce [F M28].
- Fra terra e quota la temperatura scende di 30–40 °C [F M35].

**Taratura** [C]. A marzo, con media 8 °C a terra, a 3600 m ci sono circa −15 °C. Con la formula del raffreddamento da vento `W = 13,12 + 0,6215 T − 11,37 V^0,16 + 0,3965 T V^0,16` (T in °C, V in km/h) dietro il parabrezza, a 60–100 km/h, si hanno −30/−33. Quindi: **congelamento del viso scoperto in circa 20 minuti a W = −31**. Per il resto [S]: tempo in minuti `20·exp((W + 31)/8)`; il grasso lo moltiplica per 1,5, la maschera per 3.

| T dell'aria | W a 40 km/h | W a 100 km/h | W a 160 km/h |
|---|---|---|---|
| 0 °C | −7 | −11 | −12 |
| −10 | −21 | −25 | −28 |
| −20 | −34 | −40 | −43 |
| −30 | −48 | −54 | −58 |

La formula è nata per il vento al suolo: oltre i 100 km/h è un'estrapolazione.

### 5.3 Armi, olio, ghiaccio

- Alle alte quote il freddo congela gli oli comuni per macchine e può spezzare le molle; gli otturatori tedeschi erano scaldati elettricamente, con prese per −15 e −30 °C [F M35]. Parla di macchine fotografiche, ma l'olio è lo stesso problema delle armi.
- Che la Lewis gelasse spesso in quota lo dice solo un blog [F M36, estratto]. **Non ho trovato temperature di inceppamento** per Vickers, Schwarzlose o Lewis.
- **Niente di documentato sul ghiaccio** su ali, tiranti o carburatore nel 1917–18. Regola proposta [S]: in nube fra 0 e −12 °C il ghiaccio cresce di 0,5 mm al minuto; in pioggia con `t < 0` di 2; oltre i 3 mm peggiora la resistenza del 10% per mm. Il carburatore rischia fra −5 e +15 °C con umidità oltre 0,8.
- Inceppamenti per olio denso [S]: probabilità per raffica × 1 fino a −10 °C, × 2 a −20, × 4 a −30; chi spara qualche colpo ogni 10 minuti dimezza il fattore.

### 5.4 Sole, nubi, contraerea

- Si attacca dal sole e lo si sorveglia: M27 cap. VI, M26 capp. X e XII, M13. A 200 m, sotto nubi a 1200 m con velo di foschia, un aereo passa inosservato [F M26, cap. XIV].
- Contro uno strato di nubi alte e sottili l'aereo si staglia ed è il bersaglio migliore per la contraerea; il sole forte abbaglia i serventi; la luce incerta dell'alba guasta la mira [F M27, capp. II, III, VI].
- Sotto nubi basse gli artiglieri conoscono con esattezza la quota di chi vola sotto la base [F M27, cap. VI]. In `contraerea.cpp`: se `base` è bassa e l'aereo è entro 150 m sotto, l'errore di quota va quasi a zero [S].
- Nubi sparse intorno ai 1800 m disturbano sia i cannoni sia il fotografo [F M26, cap. IX].

**Altezza del sole nei fatti noti** [C]:

| Fatto | Altezza | Azimut | Commento |
|---|---|---|---|
| 26 dic 1917, 9:00 | 8° | 137° | sole basso a SE: chi arriva da E-SE è invisibile nella foschia |
| 26 dic 1917, 12:30 | 21° | 185° | |
| 21 giu 1918, 9:00 legali | 35° | 91° | non è un sole basso: chi attacca deve salire molto |
| 16 lug 1918, 9:00 legali | 33° | 92° | la fonte dice «sole basso» |
| 9 ago 1918, 5:30 legali | −6° | 60° | primo chiarore: coerente con una partenza per Vienna |
| 27 ott 1918, 6:45 | 0° | 108° | l'attacco parte proprio al sorgere del sole (6:43) |

### 5.5 Osservazione e fotografia [F M35]

- D'inverno, sul fronte occidentale, si fotografava solo per 2–3 ore intorno a mezzogiorno nei giorni limpidi.
- La luce media cresce di circa 10 volte da dicembre a luglio; fra una mattina d'inverno e un mezzogiorno d'estate di 40–50 volte. Dalle 8 a mezzogiorno cresce di 4–5 volte.
- Le nubi la riducono a metà, a un quarto o meno.
- La foschia disturba sopra i 2000 m circa. Dopo una pioggia forte l'aria può essere così pulita che il filtro non serve.
- Il freddo può dimezzare la sensibilità della lastra fra +30 e −30 °C.

### 5.6 I servizi meteorologici

- **Austria-Ungheria** [F M37]. Le stazioni meteorologiche da campo servivano comandi e aviatori. Prima osservazione alle 4 d'estate, perché i piloti volevano i dati prima della partenza; alle 5 in primavera e autunno, alle 6 d'inverno. Quadri del tempo al mattino, a mezzogiorno e la sera; previsione serale alle 23; osservazioni extra verso le 10 e le 17, e per i voli di notte. Avvisi immediati di peggioramento agli aviatori. Nell'estate 1917 c'erano 20 stazioni sopra i 2000 m dallo Stelvio al Carso; dopo Caporetto quelle di Carinzia e Dolomiti vengono chiuse.
- **Italia** [F M38]. Regio Servizio Aerologico, creato nel 1913 da una convenzione fra il Comitato Talassografico e il Ministero della Guerra. Non ho trovato la rete e gli orari del 1917–18.
- **Regno Unito** [F M39]. Il servizio «Meteor» dà previsioni quotidiane dal 1916 e misura i venti in quota con palloncini, poi con aerei.

Nel gioco: fino a Caporetto gli austriaci prevedono bene; dopo hanno perso le vedette di Carinzia e Dolomiti. Affidabilità della previsione a 12 ore: 80% k.u.k. nell'estate 1917, 70% dopo; 70% per gli italiani [S].

### 5.7 Campi

Fango che spacca un'elica al decollo (Bishop, 1917 [F M26, cap. IV]); campo inutilizzabile per giorni dopo le tempeste invernali [F M40]; spostamento delle squadriglie nel novembre 1917 con tempo pessimo [F M17]. **Nessuna descrizione dei campi veneti nell'inverno 1917–18.** Modello [S]:

`acqua += pioggia − evaporazione` (mm; evaporazione al giorno 0,5 dic–gen, 1,5 mar, 3 mag, 4,5 lug, 1,5 ott), fra 0 e 60.

| Stato | Condizione | Attrito di rotolamento | Effetto |
|---|---|---|---|
| Asciutto | acqua < 10 | 0,05 | polvere d'estate |
| Umido | 10–25 | 0,08 | |
| Fango | > 25 | 0,15–0,25 | decollo lungo, rischio di cappottare, fango nell'elica |
| Gelato | t < −2 °C per 6 ore | 0,04 | solchi duri: carrello a rischio |
| Neve | oltre 5 cm | 0,05 + 0,01 per cm | sopra 20 cm si spala |

Il disgelo delle 11 trasforma un campo gelato in fango: d'inverno si decolla presto o si aspetta il giorno dopo.

## 6. Fisica dell'atmosfera, in formule brevi

### 6.1 Lo strato rimescolato nel giorno

Misure con ceilometro a San Pietro Capofiume, Pianura Padana orientale [F M41]: lo strato convettivo sale fino a circa 1500 m d'estate e 1000 m in primavera e autunno; d'inverno non se ne distingue uno. Dopo le 21 CET si riforma uno strato stabile sotto i 500 m. Il modello di confronto arriva d'estate a 2500 m.

| Stagione | Cima `zi` massima | Flusso di calore H al massimo, W/m² [S] | w* [C] | σ verticale massima [C] |
|---|---|---|---|---|
| Luglio, ore 14 | 1500 m | 220 | 2,1 m/s | 1,4 m/s a 450 m |
| Luglio, ore 9 | 400 | 100 | 1,0 | 0,7 a 120 m |
| Maggio, settembre | 1000 | 150 | 1,6 | 1,1 a 300 m |
| Marzo | 900 | 120 | 1,4 | 1,0 a 280 m |
| Gennaio | 300 | 30 | 0,6 | 0,4 a 90 m |

Crescita [S]: zero fino a un'ora dopo l'alba; poi `zi = 150 + (zmax − 150)·sin(π/2·(h − alba − 1)/(14 − alba))^1,3`; crollo un'ora prima del tramonto.

### 6.2 Turbolenza

**Termiche.** `w* = (g/T · zi · H/(ρ cp))^(1/3)`, di solito intorno a 1 m/s [F M10, M42].
`σw² = 1,8 w*² (z/zi)^(2/3) (1 − 0,8 z/zi)²`, con massimo a circa 0,3 zi [F M42; l'esponente due fuori parentesi è controllato con l'equazione equivalente di M10].
`σu = σv = 0,4 w* (1 + exp(−6 z/zi))` [C da M10].

**Vento sul terreno.** `u* = 0,4 U10 / ln(10/z0)`; con z0 = 0,1 m (campagna con siepi e filari) `u* = 0,087 U10`. Neutro: `σu = 2,5 u* exp(−1,5 z/h)`, `σw = 1,25 u* (1 − 0,5 z/h)` [F M10]. Al suolo `σu ≈ 0,22 U10` e `σw ≈ 0,11 U10` [C]. La regola di Dryden dà lo stesso: `σw = 0,1·W20` [F M43].

**Controllo dei preset.** Tramontana, 9,5 m/s: 0,22 × 9,5 = 2,1; il preset ha 2,2, va bene. Pioggia di giugno, 4,6 m/s: 1,0 contro 1,5, alto ma giustificabile con i rovesci. Afa: la parte meccanica è 0,25, quella termica a metà pomeriggio 1,4; il preset 1,2 va bene **solo dalle 11 alle 17**: alle 7 dovrebbe essere circa 0,3.

**Proposta** [C]: `raffica = sqrt((0,22 U10)² + (0,7 w*)²)`, e profilo in quota separato: la parte meccanica cala con `exp(−1,5 z/h)`, la parte termica segue σw di sopra e si annulla oltre `zi`. Di notte stabile resta solo la parte meccanica, dimezzata.

**Lunghezza dei vortici** [F M43]: sotto 300 m `Lw = h` e `Lu = h/(0,177 + 0,000823 h)^1,2` con h in piedi; sopra 600 m circa 530 m per tutte. Quindi Lu è 263 m a 100 m di quota e 305 a 300 [C]. Oggi `Raffica` usa 90 m fissi: giusto per la componente verticale vicino a terra, corto in quota. Proposta: `tau = clamp(h, 30, 530)/V`.

### 6.3 Nubi e umidità

`base = 125 · (T − Td)` per i cumuli di rimescolamento. Coerenza dei preset attuali [C]:

| Preset | T, umido | Base prevista | Base nel codice | Umidità che darebbe quella base |
|---|---|---|---|---|
| sereno | 15 °C, 0,50 | 1300 m | 1800 | 0,38 |
| afa | 29, 0,75 | 610 | 1500 | **0,48** |
| tramontana | 6, 0,35 | 1800 | 3000 | 0,16 (ma 3000 m va bene se sono nubi alte, non cumuli) |
| inverno | −3, 0,70 | 590 | 3000 | idem: nubi alte |
| pioggia di giugno | 13, 0,97 | 60 | 900 | non sono cumuli: nembostrato a 900 e stracci di strato a 100–300 |

L'afa vera ha umidità bassa a mezzogiorno (0,45–0,50) e alta all'alba (0,90): è la rugiada (17–19 °C) a restare costante. **Conviene conservare `Td` e ricavare `umido` dall'ora.**

Cumuli di bel tempo: compaiono quando `zi` supera la base, cioè d'estate verso le 10:30–11:30, e svaniscono verso il tramonto; copertura 0,2–0,5; spessore 200–800 m [S].

### 6.4 Vento con la quota

- Legge di potenza: esponente 1/7 su terra in aria neutra, 0,11 sull'acqua [F M44]. Il codice ha 0,16. Proposta per stabilità [S]: 0,10 nel pomeriggio convettivo, 0,16 con vento o coperto, 0,30 di notte serena.
- Il vento gira in senso orario salendo. La rotazione è forte in aria stabile e debole in aria rimescolata [F M45, estratto]; uno studio più vecchio trova il contrario per l'aria instabile, secondo lo schema di turbolenza usato [F M46, estratto]. I 25,8° del codice vanno bene come valore neutro; proposta 10° di giorno con termiche e 40° di notte serena [S].
- Getto notturno: verso le 3 il vento a qualche centinaio di metri supera quello di quota, mentre a terra è calmo; sparisce dopo l'alba [F M10]. Per i bombardieri di notte: fino a 10–12 m/s a 300 m con le maniche a vento ferme [S].

### 6.5 Fronti

Sequenze [F M47, M48]; tempi, ampiezze e colonne sul Veneto [S].

| | Fronte caldo / scirocco | Fronte freddo |
|---|---|---|
| Annuncio | cirri, poi velo; la pressione cala; pioggia dopo 6–8 ore | cirri e altostrati, meno nubi; pressione in calo |
| Meno di 6 ore | altostrati che si abbassano; a 2500 m il nembostrato può già piovere | foschia, vento da S–SE che rinforza |
| Passaggio | pioggia continua 6–12 ore, base 300–900 m, visibilità 3–6 km | minimo di pressione e salto in su di 1–3 hPa in 30 minuti; temporali o rovesci per 1–3 ore; vento che gira di colpo a N–NE, raffiche 12–20 m/s |
| Dopo | pioviggine, strati bassi, tiepido | −5…−10 °C in poche ore; visibilità 40–60 km; bora o tramontana per 12–36 ore; neve sulle cime |
| Pendenza | 1:200 [F M48], 1:300 vicino al suolo [F M10] | 1:100 vicino al suolo [F M10] |

A 30 km/h e 1:300, le nubi di 2500 m precedono la linea al suolo di 750 km: circa 25 ore; quelle a 8000 m di oltre tre giorni [C]. In pratica l'umidità arriva tutta insieme: usare 24 ore dai primi cirri e 7 dal velo compatto.

In Veneto le Alpi trattengono l'aria fredda da nord: il fronte «salta» la catena e arriva come bora improvvisa o temporale [F M4]. Il preavviso visivo dalla pianura è breve: un muro di nubi sulle Prealpi per 30–60 minuti [S].

### 6.6 Temporale come cella mobile

| Grandezza | Valore | Fonte |
|---|---|---|
| Durata di una cella | 20–30 minuti | F M16 |
| Correnti ascendenti | 10–50 m/s nei temporali; 5–15 nelle celle comuni di qui | F M10; S |
| Correnti discendenti | 5–25 m/s; dell'ordine di 10 misurati a 100 m dal suolo | F M10 |
| Colpo di vento concentrato | largo 1–4 km, dura 2–5 minuti | F M10 |
| Vento dietro il fronte di raffica | fino a 35 m/s nei casi estremi; 12–20 il caso comune | F M10; S |
| Avanzata del fronte di raffica | 5–15 m/s, spesso 100–1000 m, lungo 5–100 km | F M10 |
| Calo di temperatura | 1–3 °C misurati al passaggio; fino a 8 sotto la pioggia | F M10; S |
| Salto di pressione | `ρ w²/2`: 0,9 hPa per 12 m/s, 2,4 per 20 | C |

`V_fronte = (0,2 r² wd g ΔT/(R T))^(1/3)`, con r raggio della corrente discendente, R distanza dal centro, wd sua velocità [F M10]. Con r = 1 km, R = 3 km, wd = 8 m/s, ΔT = 4 K: 4,1 m/s; con r = 1,5, wd = 12, ΔT = 6: 7,1 m/s [C]. Va sommata al vento medio.

Sequenza a terra in un campo [S]: 15 minuti prima calma e afa, il vento soffia verso il temporale; poi raffica da N–NW 12–20 m/s con polvere; dopo 5–10 minuti pioggia 20–60 mm/h con visibilità sotto 2 km, grandine in un caso su dieci; dopo 30 minuti brezza fresca, aria pulita. Un aereo a 60 m incontra prima vento contrario e portanza, poi discendenza, poi vento in coda: con 8 m/s di discesa un caccia che sale a 5 m/s perde quota.

### 6.7 Visibilità

`x = 3,912/σ`, con contrasto minimo del 2% [F M49]. Nebbia sotto 1 km, foschia fra 1 e 5. Con strati diversi si somma lungo la linea di vista: `contrasto = exp(−Σ σi·si)`.

Contrasto residuo da 3000 m verso terra [C], con 40 km di visibilità sopra lo strato:

| Strato basso | In verticale | A 30° sull'orizzonte |
|---|---|---|
| Foschia 8 km fino a 1200 m | 0,47 | 0,22 |
| Foschia 2 km fino a 300 m | 0,43 | 0,18 |
| Nebbia 800 m fino a 200 m | 0,29 | 0,08 |

Da qui l'effetto più importante per il gioco: **da sopra si vede il campo sotto di sé e non quello davanti**, e chi sta nella foschia vede il cielo ma non è visto. Il 26 dicembre 1917 è questo caso.

## 7. I tipi di tempo in numeri [S]

Scarto di temperatura rispetto alla media del mese (§2.2). Il vento è la direzione **da cui** soffia; nel codice va invertito.

| Tipo | ΔT | T − Td alle 14 | Nubi, base | Vento 7 → 14 | Visibilità 7 → 14 | Pioggia | Altro |
|---|---|---|---|---|---|---|---|
| 1 Alta con nebbia | −2 | 2–4 | strato 0–1, base = cima nebbia | calma → 1 var. | 0,3 → 3 km | 0 | nebbia fino a 100–300 m, inversione +3…+8 K, sole sopra |
| 2 Sereno | 0 | 8–11 | 0,1–0,3 a 1300 | 1 NE → 2 SE | 15 → 30 | 0 | brina d'inverno |
| 3 Bora chiara, tramontana | −3 | 12–15 | 0,1 a 2500 | 7 → 9 NE o N | 40 → 60 | 0 | turbolenza meccanica |
| 4 Cumuli | 0 | 9 | 0,3–0,6 a 1100–1400 | 2 NE → 4 SE | 20 → 30 | rovesci isolati | celle sulle Prealpi il pomeriggio |
| 5 Afa | +2 | 11 | 0,2–0,4 a 1300 | 0,5 → 3–4 SE | 5 → 10 | 0 | foschia fino a zi, termiche forti |
| 6 Temporale | 0, poi −6 | 7 | cumulonembi, base 900 | 1 → raffica 15 N | 10 → 2 | 20–60 mm/h per 30 min | §6.6, più spesso 15–21 |
| 7 Pioggia lunga | −3 | 1–2 | 1,0 a 300–900 | 4 → 6 E–SE | 5 → 4 | 1–4 mm/h per 6–12 h | neve oltre 1500–2000 m |
| 8 Bora scura | −4 | 2 | 1,0 a 400–800 | 7 → 9 ENE | 6 → 4 | 1–2 mm/h, o neve 1 cm/h | ghiaccio in nube |
| 9 Föhn | +5 | 15 | nubi a muro sui monti, 0,1 in pianura | 3 → 5 N, raffiche nelle valli | 50 → 60 | 0 | onde e rotori sottovento al Grappa |

## 8. Sole, luna, ora

**Alba e tramonto a 45,8° N 12,3° E**, CET, orizzonte piano, rifrazione compresa [C: posizione solare a bassa precisione, errore entro 1–2 minuti].

| Data | Luce (crepuscolo civile) | Alba | Tramonto | Buio | Ore di sole | Altezza a mezzogiorno |
|---|---|---|---|---|---|---|
| 1 nov 1917 | 06:19 | 06:50 | 16:58 | 17:29 | 10:08 | 30° |
| 15 nov 1917 | 06:38 | 07:10 | 16:40 | 17:13 | 9:31 | 26° |
| 1 dic 1917 | 06:57 | 07:31 | 16:28 | 17:02 | 8:57 | 22° |
| 15 dic 1917 | 07:10 | 07:45 | 16:27 | 17:01 | 8:42 | 21° |
| 1 gen 1918 | 07:18 | 07:52 | 16:36 | 17:11 | 8:44 | 21° |
| 15 gen 1918 | 07:15 | 07:49 | 16:52 | 17:25 | 9:03 | 23° |
| 1 feb 1918 | 07:02 | 07:34 | 17:16 | 17:47 | 9:42 | 27° |
| 15 feb 1918 | 06:44 | 07:15 | 17:36 | 18:07 | 10:21 | 31° |
| 1 mar 1918 | 06:21 | 06:51 | 17:56 | 18:26 | 11:05 | 36° |
| 15 mar 1918 | 05:56 | 06:25 | 18:15 | 18:45 | 11:50 | 42° |
| 1 apr 1918 | 05:23 | 05:53 | 18:38 | 19:08 | 12:45 | 49° |
| 15 apr 1918 | 04:56 | 05:27 | 18:56 | 19:27 | 13:30 | 54° |
| 1 mag 1918 | 04:27 | 05:00 | 19:17 | 19:50 | 14:17 | 59° |
| 15 mag 1918 | 04:06 | 04:40 | 19:34 | 20:09 | 14:54 | 63° |
| 1 giu 1918 | 03:48 | 04:25 | 19:52 | 20:30 | 15:28 | 66° |
| 15 giu 1918 | 03:42 | 04:20 | 20:02 | 20:40 | 15:42 | 67° |
| 1 lug 1918 | 03:46 | 04:24 | 20:04 | 20:43 | 15:41 | 67° |
| 15 lug 1918 | 03:57 | 04:34 | 19:58 | 20:35 | 15:24 | 66° |
| 1 ago 1918 | 04:18 | 04:52 | 19:41 | 20:15 | 14:49 | 62° |
| 15 ago 1918 | 04:37 | 05:09 | 19:20 | 19:53 | 14:11 | 58° |
| 1 set 1918 | 04:59 | 05:30 | 18:51 | 19:21 | 13:20 | 53° |
| 15 set 1918 | 05:18 | 05:48 | 18:24 | 18:54 | 12:36 | 47° |
| 1 ott 1918 | 05:38 | 06:08 | 17:53 | 18:22 | 11:45 | 41° |
| 15 ott 1918 | 05:56 | 06:26 | 17:27 | 17:57 | 11:01 | 36° |
| 1 nov 1918 | 06:19 | 06:50 | 16:59 | 17:30 | 10:09 | 30° |
| 15 nov 1918 | 06:37 | 07:10 | 16:41 | 17:13 | 9:31 | 26° |

Sul versante sud del Grappa e nella stretta di Quero il sole sparisce prima: togliere 30–90 minuti d'inverno [S].

**Lune piene** [C]: 30 ott, 28 nov, 28 dic 1917; 27 gen, 25–26 feb, 27 mar, 26 apr, 25–26 mag, 24 giu, 23 lug, 22 ago, 20 set, 19–20 ott, 18 nov 1918. **Lune nuove**: 16 ott, 14 nov, 14 dic 1917; 13 gen, 11 feb, 12 mar, 11 apr, 10 mag, 8–9 giu, 8 lug, 6 ago, 5 set, 5 ott, 3 nov 1918. Le incursioni notturne che ho trovato cadono vicino al plenilunio (28–30 dicembre, 26–27 gennaio). La notte del 14–15 giugno la luna, illuminata per circa un terzo, tramonta verso le 23:25 CET (00:25 legali); da lì al crepuscolo delle 3:42 è buio completo.

**Ora legale** [F M50, banca dati IANA]:

| Periodo | Italia | Austria-Ungheria | Differenza fra gli orologi |
|---|---|---|---|
| 1 apr – 15 apr 1917 | legale | CET | Italia +1 h |
| 16 apr – 16 set 1917 | legale | legale | 0 |
| 17 set – 30 set 1917 | legale | CET | Italia +1 h |
| 1 ott 1917 – 9 mar 1918 | CET | CET | 0 |
| **10 mar – 14 apr 1918** | legale | CET | **Italia +1 h** |
| 15 apr – 15 set 1918 | legale | legale | 0 |
| **16 set – 6 ott 1918** | legale | CET | **Italia +1 h** |
| dal 7 ott 1918 | CET | CET | 0 |

Il 15 giugno 1918 l'alba è alle 4:20 CET, cioè alle **5:20 per tutti e due gli eserciti**. Conviene che `ora` sia sempre CET e che la schermata mostri l'ora della fazione.

## 9. Proposta per il motore [S]

**Dati nuovi.** Tutto quello che cambia nel tempo sta in una funzione deterministica `Meteo in(giorno, ora, posto)`, non in uno stato casuale durante il volo. Il seme dipende solo dal giorno.

| Campo nuovo | Unità | Serve a |
|---|---|---|
| `td` | °C | umidità e base dei cumuli dall'ora |
| `zi`, `wstar` | m, m/s | termiche, foschia, cumuli |
| `inversione`, `inv_cima` | K, m | correzione di `aria(h)`: +ΔT lineare fino alla cima, poi gradiente normale |
| `nebbia_cima`, `nebbia_vis` | m, m | strato basso; dissolvimento con §2.5 |
| `visibile_alta` | m | sopra lo strato rimescolato |
| `strato2` (copertura, base, cima) | – | nubi alte che stagliano gli aerei; nembostrato sopra stracci bassi |
| `p0` | hPa | densità (1% ogni 10 hPa) e altimetro da ritarare |
| `fronte` (ora, tipo, direzione) | h | passaggio durante la sortita |
| `celle[]` (posto, moto, età) | – | temporali §6.6 |
| `neve`, `acqua_suolo`, `gelo` | cm, mm | stato del campo §5.7, persistente fra i giorni |
| `z_piave` | m | guadi, ponti, isole §4 |

**Calendario.** Una riga per ciascun giorno di §3 con il tipo; i buchi si riempiono con la catena di §2.7 partendo dal tipo noto più vicino. Il debriefing può dire se il tempo di quel giorno è documentato o ricostruito.

**Effetti sui due campi.** Con la foschia di pianura e il sole a SE, chi attacca da est al mattino è favorito; dal primo pomeriggio lo è chi viene da ovest. Con la bora gli austro-ungarici arrivano con il vento in coda e tornano contro vento; per gli italiani è l'opposto, e un aereo danneggiato rientra più facilmente. Con lo scirocco il plafond basso chiude il Grappa e lascia volare in pianura.

**Ordine di lavoro consigliato**: (1) `ora`, temperatura e `td`; (2) nebbia con cima e visibilità a strati; (3) termiche; (4) calendario storico e fiume; (5) fronti; (6) celle; (7) suolo, ghiaccio, armi fredde.

## 10. Contraddizioni

1. **Piena del Piave a fine ottobre 1918.** I racconti dell'attacco parlano di fiume in piena il 24–28; l'idrometro di Zenson dà 1,60–1,35 m in calo, con il massimo di 3,80 il 18. Possono stare insieme: 1,45 m sono un metro e più sopra la magra estiva, e i guadi avevano acqua al petto. Dalton nota un calo di alcuni pollici nella notte prima del 24.
2. **17 giugno 1918.** M13: nubi e pioggia tengono a terra tutti. Bollettino del 18: gli aviatori hanno combattuto sotto la pioggia dirotta. Proposta: niente caccia in quota, molti attacchi rasenti.
3. **Battaglia del Solstizio e aria.** Un dispaccio (estratto) dice che la foschia impedì il volo quasi per tutta la battaglia; i bollettini danno attività ogni giorno e 11 abbattimenti il 20.
4. **Ritirata austro-ungarica, 22–23 giugno.** Vienna la spiega con il fiume alto (M51); il commento italiano dice che il Piave era in magra e guadabile (M18). Cavan e Osborn parlano di piogge torrenziali e ponti distrutti prima, intorno al 18 (M52, M53). Le due cose stanno in giorni diversi; manca l'idrometro.
5. **Vento medio a Istrana**: 3,0–3,4 m/s contro 0,7–1,2 (§2.4).
6. **Ora dei temporali**: un massimo solo alle 17–18 (M14) o due, alle 14 e alle 20 (M15). I due studi hanno periodi e aree diverse. Proposta: 14–21 con massimo alle 17.
7. **Volo su Vienna**: partenza 5:30 (M21) o 5:50 (bollettino). «Sereno alla partenza» e «non lievi difficoltà atmosferiche» lungo la rotta.
8. **«Sole basso» alle 9** a giugno e luglio (M13), quando è a 33–35° anche con l'ora legale.
9. **Diario e ricordo di Dalton** sulla ritirata dal 24 ottobre (§3.1).
10. **Rotazione del vento** con aria instabile (§6.4).

## 11. Che cosa non ho trovato

- Temperature, pressioni e pioggia **giornaliere** del 1917–18 per Treviso, Venezia, Conegliano. Esistono però gli estremi giornalieri di Padova dal 1774 [F M6], pubblicati dagli autori come dati aperti: è la strada migliore per fissare `t0` giorno per giorno. Non li ho scaricati.
- Nebbia a Padova, Treviso e Venezia nel 1917 e 1918: solo nel grafico di M12.
- Dati di Conegliano; vento, visibilità e base delle nubi per ora; zero termico mensile.
- Venti della stretta di Quero; ora di arrivo della brezza di mare misurata in pianura.
- Condizioni meteo dirette a Istrana il 25 dicembre 1917; tempo dal 10 all'11 e dal 13 al 15 novembre 1917.
- Livello del Piave fra il 15 giugno e il 20 luglio 1918, e tutto il 1917.
- Limiti scritti di vento, nubi e visibilità per i reparti italiani, britannici o austro-ungarici; limite di vento del pallone Avorio-Prassone.
- Temperatura a cui si inceppavano le armi; casi di ghiaccio su aerei del 1917–18.
- Stato dei campi veneti nell'inverno 1917–18; organizzazione del servizio aerologico italiano in guerra (articolo di Linguerri, solo sommario).

Non ho potuto aprire: `acq.isprambiente.it` (non risponde), zobodat.at e il museo dell'USAF (403), Papers Past (pagine vuote).

## 12. Fonti

Consultate nel dicembre 2026. Molte pagine web sono state lette con uno strumento che ne estrae le risposte: le parafrasi dei libri vanno ricontrollate sul testo prima di citarle alla lettera.

- **M1** Treviso Sant'Angelo, normali 1961–90 e 1971–2000 (Aeronautica Militare): https://it.wikipedia.org/wiki/Stazione_meteorologica_di_Treviso_Sant%27Angelo
- **M2** Treviso Istrana, normali: https://it.wikipedia.org/wiki/Stazione_meteorologica_di_Treviso_Istrana
- **M3** Venezia Tessera, normali: https://it.wikipedia.org/wiki/Stazione_meteorologica_di_Venezia_Tessera
- **M4** ARPAV, Centro Meteorologico di Teolo, clima della provincia di Venezia, 2003: https://protezionecivile.cittametropolitana.ve.it/sites/default/files/DocScaricabili/APPENDICI_pdf/10-RISCHIO%20CLIMATICO/Clima%20Venezia%20DEF.pdf
- **M5** Tutiempo, Istrana, valori annui: https://en.tutiempo.net/climate/ws-160980.html
- **M6** Stefanini e altri, serie di Padova 1725–2023, *Climate* 12, 86 (2024): https://iris.cnr.it/retrieve/84935bce-e582-40e9-97d7-0b3b341bfe9a/climate-12-00086.pdf ; neve e ondate di freddo, *Climate* 13, 70 (2025): https://www.mdpi.com/2225-1154/13/4/70
- **M7** Dalton, *With British Guns in Italy*: https://www.gutenberg.org/cache/epub/10107/pg10107.html
- **M8** Quotidiano.net, zero termico record (estratto): https://www.quotidiano.net/meteo/previsioni-pioggia-grandine-quando-zero-termico-record-ufbg883b
- **M9** WeatherOnline, *The Bora* (estratto): https://webarchive.library.unt.edu/web/20170119202303/http://www.weatheronline.co.uk/reports/wind/The-Bora.htm
- **M10** Stull, *Practical Meteorology* (CC BY-NC-SA) e *Meteorology for Scientists and Engineers*: strato limite https://www.eoas.ubc.ca/books/Practical_Meteorology/prmet102/Ch18-abl-v102.pdf ; temporali https://www.eoas.ubc.ca/books/Practical_Meteorology/prmet102/Ch15-Thazards-v102.pdf ; venti locali https://www.eoas.ubc.ca/books/Practical_Meteorology/mse3/Ch17-Local.pdf ; fronti https://www.eoas.ubc.ca/books/Practical_Meteorology/mse3/Ch12-Fronts.pdf
- **M11** Giovannini e altri, venti della valle dell'Adige, 2017: https://iris.unitn.it/bitstream/11572/197517/6/the%20thermally.pdf
- **M12** Nebbia a Padova, *Climate* 13, 224 (2025): https://www.mdpi.com/2225-1154/13/11/224
- **M13** *The Air Battles over the Piave*: https://warhistory.org/de/article/the-air-battles-over-the-piave
- **M14** Feudale, Manzato, Micheletti, fulmini nel Nord-Est, *Adv. Sci. Res.* 10, 77 (2013): https://asr.copernicus.org/articles/10/77/2013/asr-10-77-2013.pdf
- **M15** Bernardi e altri, EGU 2005: https://meetings.copernicus.org/www.cosis.net/abstracts/EGU05/08834/EGU05-J-08834.pdf
- **M16** https://en.wikipedia.org/wiki/Thunderstorm
- **M17** Cavara, *Voli di guerra. Impressioni di un giornalista pilota*: https://www.gutenberg.org/cache/epub/57977/pg57977-images.html
- **M18** Gazzetta Ufficiale del Regno, «Cronaca della guerra», circa 75 numeri dal 25 ottobre 1917 al 4 novembre 1918. Indirizzo: `https://www.gazzettaufficiale.it/eli/gu/AAAA/MM/GG/N/sg/pdf`. Numeri usati: 1917: 26/10 n. 253, 14/11 n. 268, 24/12 n. 302, 26/12 n. 303, 27/12 n. 304, 28/12 n. 305. 1918: 28/1 n. 23, 4/2 n. 29, 18/2 n. 41, 4/3 n. 53, 11/3 n. 59, 22/4 n. 95, 6/5 n. 107, 14/6 n. 140, 17/6 n. 142, 18/6 n. 143, 19/6 n. 144, 21/6 n. 146, 22/6 n. 147, 25/6 n. 149, 10/8 n. 189, 17/10 n. 245, 18/10 n. 246, 26/10 n. 253, 28/10 n. 254, 2/11 n. 258. Il testo riconosciuto ha molti errori.
- **M19** Canadian Warplane Heritage, W. G. Barker (estratto): https://caspir.warplane.com/pdoc/pn/600026143
- **M20** Stampa neozelandese, 21–22 dicembre 1917 (estratto): https://paperspast.natlib.govt.nz (copie non leggibili)
- **M21** https://it.wikipedia.org/wiki/Volo_su_Vienna
- **M22** The Long, Long Trail, Vittorio Veneto: https://www.longlongtrail.co.uk/?p=2799
- **M23** Trevelyan sul passaggio del Piave: https://bac-lac.wayback.archive-it.org/web/20171107155735/http:/firstworldwar.com/source/vittorio_trevelyan.htm
- **M24** Guzzo, tesi, Università di Padova 2016–17, p. 13: https://thesis.unipd.it/retrieve/5553d8af-1b91-4e9b-9fb3-2b30c95c466f/diapo_pro_Guzzo.pdf
- **M25** https://en.wikipedia.org/wiki/Second_Battle_of_the_Piave_River
- **M26** Bishop, *Winged Warfare*: https://gutenberg.org/cache/epub/75637/pg75637-images.html
- **M27** Bott, *Cavalry of the Clouds*: https://gutenberg.org/cache/epub/31211/pg31211-images.html
- **M28** Walcott, *Above the French Lines*, lettere del 1917: https://www.gutenberg.org/files/62480/62480-h/62480-h.htm
- **M29** Storia ufficiale canadese, cap. sul 1917: https://www.canada.ca/content/dam/themes/defence/caf/militaryhistory/dhh/popular/airmen-ww1-10.pdf
- **M30** https://en.wikipedia.org/wiki/Kite_balloon
- **M31** https://en.wikipedia.org/wiki/Caquot_kite_balloon
- **M32** Canadian War Museum: https://www.warmuseum.ca/firstworldwar/?p=1291
- **M33** Recensione dei libri di A. S. G. Lee: https://oikofuge.com/lee-no-parachute-open-cockpit/
- **M34** Maschere di pelle e grasso di balena: solo estratto di ricerca, pagina d'origine non accertata
- **M35** Ives, *Airplane Photography*, 1920: https://gutenberg.org/files/53508/53508-h/53508-h.htm
- **M36** Blog, Lewis gelate in quota (estratto): https://laststandonzombieisland.com/tag/rfc/
- **M37** Sonnblick-Verein, annuario XXVI–XXVII, 1917–18, stazioni meteorologiche al fronte: https://opac.geologie.ac.at/ais312/dokumente/Sonnblick-Verein_JB026-027_1917-18_018-030.pdf
- **M38** Linguerri, *Sulle ali del vento*, *Physis* 2016, sommario: https://cris.unibo.it/handle/11585/600464
- **M39** Met Office, prima previsione militare: https://www.metoffice.gov.uk/research/library-and-archive/archive-hidden-treasures/first-military-forecast
- **M40** Hall, *High Adventure*, inverno 1916–17: https://www.gutenberg.org/files/24570/24570.txt
- **M41** ENEA RT/2021/8, strato limite a San Pietro Capofiume: https://iris.enea.it/bitstream/20.500.12079/58804/1/RT-2021-08-ENEA.pdf
- **M42** Varianza verticale nello strato convettivo, *ACP* 23, 4045 (2023): https://acp.copernicus.org/articles/23/4045/2023/
- **M43** Modello di Dryden: https://www.mathworks.com/help/aeroblks/drydenwindturbulencemodelcontinuous.html
- **M44** https://en.wikipedia.org/wiki/Wind_profile_power_law
- **M45** Rotazione del vento e stabilità (estratto): https://arxiv.org/pdf/2309.06650
- **M46** EGU 2005, rotazione e stabilità (estratto): https://meetings.copernicus.org/www.cosis.net/abstracts/EGU05/05221/EGU05-J-05221.pdf
- **M47** https://en.wikipedia.org/wiki/Cold_front
- **M48** https://en.wikipedia.org/wiki/Warm_front
- **M49** https://en.wikipedia.org/wiki/Visibility
- **M50** Banca dati IANA dei fusi orari, letta in locale con `zdump` (Europe/Rome, Vienna, Budapest)
- **M51** Kervarec, con il comunicato di Vienna: https://bac-lac.wayback.archive-it.org/web/20171107155705/http://firstworldwar.com/source/piave_kervarec.htm
- **M52** Dispaccio di Cavan: https://thegazette.co.uk/London/issue/30966/supplement/12484/data.pdf
- **M53** Osborn: https://bac-lac.wayback.archive-it.org/web/20171107155735/http:/firstworldwar.com/source/piave_osborn.htm
- **M54** Battaglia aerea di Istrana, orari (allarme verso le 9): https://en.wikipedia.org/wiki/Air_Battle_on_Istrana
- **M55** Aeronautica Militare, il tempo a Caporetto: https://www.meteoam.it/it/in-primo-piano/quando-la-meteorologia-entra-nella-storia--il-meteo-come-regista-degli-eventi-umani
