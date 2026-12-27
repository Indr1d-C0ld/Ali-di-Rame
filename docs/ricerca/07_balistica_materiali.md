# Balistica, munizioni, effetti terminali e materiali: dossier per il controllo del modello

Raccolto il 23 e 24/12/2026. Nel progetto non è stato modificato nulla.

**Come leggere i segni**

- **[F]** cifra letta nella pagina citata.
- **[F-e]** cifra vista solo in un estratto del motore di ricerca: la pagina non è stata aperta. Da ricontrollare prima di citarla.
- **[F-d]** fonte debole: forum, blog, sito divulgativo, o un libro citato da un forum.
- **[C]** calcolo mio, con la formula.
- **[S]** stima dichiarata.

Le sigle F13–F53 sono quelle dei dossier 01, 03 e 05. Le fonti nuove sono R1–R52, in fondo.

---

## 0. Che cosa correggere nel modello, in ordine d'importanza

| # | Dove | Oggi | Che cosa dicono i dati | Forza |
|---|---|---|---|---|
| 1 | `terra.cpp:150` + `scena.cpp:91` | le schegge a terra rallentano con la legge delle pallottole, k = 0,0011 /m | una scheggia da 4,5 g perde 1/e della velocità in circa 59 m, non in 909. A 100 m: 111 m/s invece di 538 (§4.3) | [C] solido |
| 2 | `scena.cpp:91`, `equipaggio.cpp:28` | k = 0,0011 uguale per tutti i calibri e a ogni quota | Mk VII circa 0,0009; 8 mm 0,0012–0,0013; 6,5 mm 0,0013–0,0014 (medie su 600 m al livello del mare); tutto × ρ/ρ0, cioè 0,74 a 3.000 m (§1.2) | [C] su [F] |
| 3 | `albatros_d3_oef153.toml` | 520 colpi/min per arma, sincronizzate | 360–400 con quasi tutti i sincronizzatori, massimo 500 (§1.5) | [F], tre fonti |
| 4 | `scena.cpp:60` | esplosivo = 0,42 × peso della bomba | Cooper da 20 libbre: 17–19 %. 0,42 è da bomba da demolizione a parete sottile (§4.4) | [F] per la Cooper; bombe austriache e italiane non trovate |
| 5 | `contraerea.cpp:204` | lo scoppio dello shrapnel aggiunge 46 m/s | 83,5 m/s nel 3 pollici americano; 76–91 nell'Ehrhardt (§4.1) | [F] |
| 6 | `terra.cpp:145` | 420 schegge al massimo | una bomba a frammentazione da 20 libbre ne ha 1.400–2.200 capaci di ferire (§4.3) | [F] 1944, [C] |
| 7 | `colpi.cpp:614` | il sincronizzatore ha solo una soglia bassa di giri | le Schwarzlose avevano una **fascia**: fuori da 1.000/1.100–1.600 giri il tiro non era sicuro (§1.5) | [F] |
| 8 | `colpi.cpp:650` | il gelo aumenta gli inceppamenti | la M7/12 perdeva anche **cadenza** e si fermava sopra i 3.000 m circa (§1.6) | [F] |
| 9 | armi Schwarzlose | v0 = 620 m/s | 572–625 secondo la fonte; canna di 526–530 mm (§1.1) | contraddizione aperta |
| 10 | `struttura.cpp` | 1,12 × il richiesto sui cavi | aggiungere il rendimento dell'attacco: 68 % per la corda di pianoforte con anello e manicotto (§5.2) | [F] |

**Che cosa regge bene al confronto**

- Accensione della tracciante (0,9–1,6 s) e dell'incendiaria (0,32–0,78 s).
- Carne: il modello dà 554 m/s dopo 13,5 cm, la prova americana 542.
- Pallette: 1/e in 150 m.
- Acciaio dolce, corazza e terra. L'abete invece è troppo tenero del 22 %: 1.797 mm contro 1.473.
- Coefficienti di rottura dei caccia, fra 6,5 e 7.

---

## 0 bis. Che cosa è entrato nel gioco (24 dicembre 2026)

| Riga di §0 | Come è adesso | Verificato con |
|---|---|---|
| 1, 2 | ogni proiettile porta la sua frenata (`Colpo::k`) e l'aria la riduce con la quota e la temperatura; sotto i 380 m/s frena meno. Schegge: 1/(340·m^⅓) | `prove_balistica`: 7,7 a 600 m 428 m/s, 8 mm 304, 7,7 a 3.000 m di quota 500 |
| 3, 7 | la sincronizzata spara un colpo ogni tanti giri: 2,4 la Vickers, 4 la Schwarzlose (massimo 400). Fuori dalla fascia 1.100–1.600 fora l'elica | `prove_balistica`: 350 colpi al minuto a 1.400 giri; a 1.900 pale forate |
| 4, 6 | bomba da 10 kg: 1,8 kg di esplosivo e 7,8 kg di ghisa; fino a 3.000 schegge, massa media secondo il peso della ghisa | `prove_balistica`: fanti feriti quasi tutti a 5 m, circa metà a 11 m, pochi a 30 m |
| 5 | shrapnel +83,5 m/s | `prove_contraerea` |
| 8 | il gelo toglie cadenza e moltiplica gli inceppamenti; soglie per arma [S] | `prove_balistica`: a 3.500 m d'inverno la Schwarzlose si ferma, la Vickers dura molto di più |
| 9 | resta 620 m/s; la contraddizione è scritta nell'enciclopedia | – |
| 10 | un cavo che cede, quattro volte su cinque si sfila dall'attacco [S] | – |
| abete | σ ritarato: 1.475 mm contro 1.473 | grafico della penetrazione |

**Strutture.** Oltre 0,65 del carico di rottura il legno prende una svergolatura che resta [S sulla soglia, C sulla torsione]; oltre 0,82 un cavo si allunga e porta il 30 % in meno [S]. L'umidità toglie fino all'8 % circa. Un foro nel longherone pesa secondo il momento flettente di quel punto: molto agli attacchi, quasi niente al quinto della campata.

**Contraerea.** Errori di mira e di spoletta allargati: su dieci serie da trenta passaggi in linea retta fra 1.500 e 3.000 m, circa 30.700 colpi e sei aerei perduti, cioè circa 5.100 per aereo; la media tedesca del 1918 è 5.040.

**Duelli.** Su 45 duelli fra Hanriot e Albatros, partiti alla pari e con piloti che si vedono, l'Albatros è perduto 24 volte e l'Hanriot 5; negli altri casi uno dei due si sgancia o il tempo finisce. Cause dell'Albatros: benzina 11, pilota 7, motore 4, ala 2. Nessuno scontro in volo in questa serie; prima della correzione erano 8 o 9 ogni 20 duelli. È un confronto alla pari, senza sorpresa né sole: non dice come andava in guerra.

## 1. Balistica esterna e armi

### 1.1 Velocità iniziale e massa

| Cartuccia | Massa | V0 | Fonte |
|---|---|---|---|
| .303 Mk VII (7,7×56R) | 174 gr, 11,28 g | 2.440 ft/s, 744 m/s | [F] R1, R2 |
| 8×50R M93 | 244 gr, 15,8 g | 2.030–2.035 ft/s, 619–620 m/s (fucile) | [F] R3, R4 |
| 8×50R M90 | 244 gr | 1.950 ft/s, 594 m/s | [F] R4 |
| 8×50R dalla Schwarzlose | | **572 m/s** (Varriale); 600, 620, 625 (schede divulgative) | [F] R5; [F-e] |
| 8×50R di fabbricazione italiana | 15,55–15,70 g | non data | [F] R6 |
| 6,5×52, palla tonda | 162 gr, 10,5 g | circa 2.300 ft/s, 700 m/s | [F] R7 |
| 6,5×52 dalla Fiat-Revelli, canna 654 mm | | 634, 660–680, 800 m/s | [F-e], tre schede in disaccordo |
| 6,5 perforante | 124 gr, 8,03 g | circa 800 m/s | [F] R7; [F-e] |

- Energia alla volata [C, ½mv²]: Mk VII 3.120 J. 8 mm 3.040 J a 620 m/s, 2.585 a 572. 6,5 mm 2.185 J a 645.
- **Lunghezza di canna.** Nessuna misura d'epoca. Prove moderne: da 8 a 25 ft/s per pollice, e la regola fissa non è affidabile [F] R8. La carabina M1890 perdeva circa 200 ft/s sul fucile [F] R4. Una Schwarzlose da 526–530 mm che dia quanto un fucile da 765 è poco credibile: 572 è più coerente [S].

### 1.2 Velocità lungo la traiettoria

Dati letti o visti:

- .303 Mk VII, da estratti del *Textbook of Small Arms* 1929 [F-e]: 2.200 ft/s a 100 iarde, 880 a 1.300, 600 a 2.000, 300 a 3.000. Tempi: 0,2 s a 100 iarde, 1 s a 600, 3,1 s a 1.300.
- Kynoch [F-e]: 2.450 alla volata, 2.356 a 50 iarde, 2.260 a 100.
- 6,5 Carcano, prove dell'esercito americano [F] R9: circa 2.160 ft/s alla volata; 1.904 a 60 iarde; 1.929 oppure 1.858 a 70.
- Coefficiente balistico G1 della Mk VII: 0,467 [F-e]; 0,492 per una palla moderna simile [F-d] R10.

Decadimento medio **k = ln(v0/v)/x** [C]:

| Da | k (1/m) |
|---|---|
| Mk VII, Textbook, 100 iarde | 0,00113 |
| Mk VII, Kynoch, 100 iarde | 0,00088 |
| Mk VII, Textbook, 1.300 iarde | 0,00086 |
| 6,5, prove americane, 60–70 iarde | 0,0018–0,0024 (la V0 nominale è probabilmente troppo alta) |

Tabella calcolata [C]: `dv/dx = −ρ·(π/8)·Cd_G1(M)·v/BC`, atmosfera standard, passo 0,5 m. BC: Mk VII 0,467 [F-e]. Per le palle tonde la densità sezionale è 0,334 (8 mm) e 0,326 (6,5 mm) [C]; i BC usati, 0,33 e 0,30, supporrebbero un fattore di forma fra 1,0 e 1,1 [S].

| Velocità in m/s a | 100 m | 200 | 300 | 400 | 500 | 600 | tempo a 600 | k medio |
|---|---|---|---|---|---|---|---|---|
| Mk VII, livello del mare | 683 | 625 | 571 | 519 | 471 | 428 | 1,07 s | 0,00092 |
| Mk VII, 3.000 m | 699 | 656 | 615 | 575 | 536 | 500 | 0,99 s | 0,00066 |
| *modello, 744 m/s* | *667* | *597* | *535* | *479* | *429* | *385* | | *0,0011* |
| 8 mm (620), mare | 544 | 475 | 414 | 365 | 329 | 304 | 1,46 s | 0,00119 |
| 8 mm (620), 3.000 m | 564 | 510 | 461 | 417 | 378 | 345 | 1,32 s | 0,00097 |
| *modello, 620 m/s* | *555* | *498* | *446* | *399* | *358* | *320* | | *0,0011* |
| 6,5 mm (645), mare | 559 | 482 | 415 | 361 | 324 | 298 | 1,46 s | 0,00129 |
| 6,5 mm (645), 3.000 m | 582 | 522 | 467 | 418 | 375 | 341 | 1,31 s | 0,00106 |
| *modello, 645 m/s* | *578* | *518* | *464* | *415* | *372* | *333* | | *0,0011* |

**Proposta [C]:** `k = k0 · ρ/ρ0`, con k0 = 0,0009 (7,7), 0,0013 (8 mm), 0,0014 (6,5). Per il 7,7 conta poco sotto i 200 m; oltre i 300 m in quota la differenza supera il 10 %. Densità relativa: 0,907 a 1.000 m; 0,822 a 2.000; 0,742 a 3.000; 0,669 a 4.000; 0,601 a 5.000.

Traiettoria della Mk VII:

- caduta circa 3 pollici a 100 iarde e 13 a 200 (Mk VI: 4,5 e 20) [F] R11;
- alzo per 800 iarde: 5,7 piedi sopra la linea di mira a 200, 8,6 a 400, 7,6 a 600; massimo 8,75 a 470 [F] R12.

### 1.3 Dispersione

- Zona efficace da treppiede, profondità × larghezza [F] R13. Mk VII: 220 iarde × 2,5 piedi a 500 iarde; 140 × 5 a 1.000; 70 × 10 a 1.500; 60 × 17,5 a 2.000. Mk VI: 150 × 4 a 500; 70 × 8 a 1.000.
- Larghezza angolare totale [C]: **1,7 mrad** per la Mk VII a 500 e 1.000 iarde, 2,2 a 1.500, 2,9 a 2.000. Mk VI: 2,7.
- **Nessuna misura per un'arma montata su un aereo della Grande Guerra.**
- Modello: 0,0022 triangolare, quindi ±4,4 mrad e σ = 1,8 mrad [C]. È due o tre volte più largo del treppiede. Plausibile su un castello leggero con il motore acceso, ma resta [S].

### 1.4 Regolazione delle armi

- Vickers inglesi fatte incrociare a sole 50 iarde (46 m) [F-d] R14, dal libro *Flying Guns: World War I*.
- Per Richthofen è riportata la preferenza per armi parallele fino a 150 m [F-d] R14, seconda mano.
- I disegni di fabbrica mostrano di solito armi parallele, a circa 80 cm fra Lewis e Vickers sull'S.E.5a [F-d] R14.
- Molti piloti decidevano da sé al poligono della squadriglia [F-d].
- **Fronte italiano: niente.** Buona materia per la personalizzazione: 50, 100, 150 m o parallele, secondo il pilota [S].

### 1.5 Cadenza, libera e sincronizzata

| Arma | Colpi/min | Fonte |
|---|---|---|
| Vickers di terra | 500 | [F] R13 |
| Vickers d'aereo, prime | circa 450 | [F-d] R15 |
| Vickers con comando C.C. | 600 senza colpi fuori tempo | [F-d] R16, citando il manuale |
| Vickers con acceleratore Hazelton | 850 massimo ufficiale, fino a circa 1.000 | [F] R15 |
| Schwarzlose M7 | 400 | [F] R17 |
| Schwarzlose M7/12 | 500–580 (R17); **350–430** (R5) | contraddizione |
| Schwarzlose M16 | circa 600 (R17); 560–580 (R5) | [F] |
| Schwarzlose M16A, dell'osservatore | circa 880 | [F] R17, R18 |
| Fiat-Revelli | 500 ufficiali, 400–450 reali; pratica 250 | [F-e] |

Schwarzlose **sincronizzate**:

- Daimler 360, 380 con la M16; Bernatzik 380–400; Zaparka fino a 500; Král 360–380 [F] R19.
- Altra fonte: massimo 400 a 1.600 giri, un colpo ogni quattro giri d'elica; Bernatzik e Daimler toglievano il 55 % alla M16 [F] R17.
- Fasce sicure [F] R17: M7/12 con Zaparka 1.000–1.600 giri; M16 con Zaparka 600–1.600; M7/12 con Daimler 1.100–1.600; M16 con Daimler dal minimo a 1.600.
- Il Daimler faceva sparare le due armi alternate, ogni due giri; il Bernatzik aveva una cadenza irregolare ad alti giri; il Priesel, provato nell'ottobre 1917, diventò l'impianto normale nel 1918 [F] R5.
- Meno di 300 M16 in servizio a marzo 1918 [F] R17: su un'Oeffag 153 dei primi mesi del 1918 la M7/12 è la scelta normale [S].

**Proposta [S su F]:** Oeffag 153 a 380 colpi/min per arma, cadenza legata ai giri, fascia 1.100–1.600. Brandenburg fissa sincronizzata: gli stessi valori invece di 500. Osservatore: 450 con la M7/12, 880 con la M16A.

### 1.6 Inceppamenti, calore, freddo

- **Nessuna fonte dà una frequenza per colpo.** Il valore del modello (0,0022, uno ogni 450 colpi) resta [S].
- Cause documentate: bossoli difettosi o fuori misura, nastri di tela umidi o lenti, molla mal regolata, grasso rappreso, estrazione mancata [F] R13, [F-d] R20, R21.
- In aria si risolveva con il riarmo un colpo sfasato. Bossolo spezzato e percussore rotto si riparavano solo a terra [F-d] R20, R21. Da qui la quota di inceppamenti non rimediabili.
- Per Scaroni e il suo motorista è riportato lo scarto fino al 70 % delle cartucce controllate [F-d] R21. Ottimo tratto di carattere: chi sceglie le cartucce s'inceppa meno.
- **Freddo.** M7/12: rallentava e si fermava sopra i 10.000 piedi (3.050 m); con la modifica Král circa 18.000 piedi (5.500 m); M16A 23.000 piedi (7.000 m) [F] R17. L'olio inglese per le armi d'aereo era la qualità P.924, anticongelante [F-e]. I nastri umidi gelavano in quota [F-e].
- Le Oeffag portarono le armi sul dorso a fine serie 253, per tenerle calde [F] R22. La Schwarzlose spruzzava olio su ogni cartuccia; senza olio l'estrattore strappava i fondelli [F] R22.
- **Calore.** L'acqua di una Vickers raffreddata ad acqua bolle dopo circa 350 colpi continui [F-e]. Cambio canna in 10–15 s, a terra [F] R13. Vita della canna: usura visibile verso i 2.000 colpi, prove fino a 8.000 [F] R23. Nessun dato per la canna raffreddata ad aria in volo.

---

## 2. Munizioni

### 2.1 Inglesi (Vickers degli Hanriot)

| Tipo | Dati | Fonte |
|---|---|---|
| Tracciante VII.T, 23/6/1916 | 167 gr, perossido di bario e magnesio (18 gr); traccia almeno 800 iarde | [F] R24 |
| Tracciante VII.G (SPG), 18/10/1916 | 158–168 gr, circa 2.380 ft/s | [F] R24 |
| Tracciante Mk I | 75 iarde | [F] R2 |
| Buckingham Mk I | 170 gr, fosforo giallo, fumo fino a 1.000 iarde | [F] R25 |
| Buckingham VII.B | circa 137 gr, efficace circa 250 iarde | [F] R25; **350** per un'altra scheda [F-e] |
| Buckingham Mk III | 147 gr, 500 iarde, naso piatto per i palloni | [F] R25 |
| Pomeroy Mk I, ago 1916; Mk II, feb 1917 | 155 e 167 gr; 15 gr di dinamite al 73 %, poi 60 % | [F] R26 |
| Brock VII.K, fine 1916 | 149 gr, clorato di potassio, circa 2.380 ft/s | [F] R26 |
| R.T.S. Mk II, feb 1918 | 3 gr di nitroglicerina e 8 di fosforo, circa 2.200 ft/s | [F] R26 |
| Perforanti S, P, F, W | nuclei da 33, 80, 67, 93 gr | [F] R2 |

- **Durata [C con la tabella 1.2]:** 800 iarde sono circa 1,4 s; 250, 350 e 500 iarde sono 0,34, 0,50 e 0,76 s. I valori del modello corrispondono.
- **Traiettoria.** Tracciante più leggera e più lenta dell'ordinaria: non segue la stessa curva. Con 2.380 contro 2.440 ft/s la caduta iniziale è maggiore del 5 % [C, (2440/2380)²]; oltre le 300 iarde la differenza cresce perché la palla si svuota [S].
- **Colore della traccia: non dichiarato** in nessuna fonte letta.

### 2.2 Austro-ungariche e tedesche

- M.08 perforante; M.17 e M.18 incendiarie appuntite; esplosiva a naso tozzo per i palloni [F] R17.
- Palle esplosive di calibro da fucile già nel 1914, per le armi da terra contro i palloni; migliorate nel 1917 [F-d] R27.
- Gli Albatros usavano la solita mescolanza di incendiarie, traccianti, esplosive e perforanti; munizioni davvero efficaci solo a fine 1918, tipi SP e XX [F] R5.
- Tedesca al fosforo: 0,8 g, brucia per 300–400 m [F-d] R27. A velocità da 8 mm sono 0,6–0,85 s [C].

### 2.3 Italiane, 6,5 mm

- Perforante «Perego», nucleo d'acciaio, 1917–18, forse dal 1916 [F] R28.
- E.P., esplosiva-perforante, 1916, distribuzione sconosciuta [F] R29.
- B.T.S. (Bontempelli-Tealdi-Suppo), fumogena, luminosa e incendiaria, palla di rame con due fori [F] R30.
- L, luminosa, punta rossa [F] R31. L.I. di Bologna [F] R32.
- Portata della traccia e pesi delle cariche: non trovati.

### 2.4 Nastri e limiti d'uso

- **Mescolanze sul fronte italiano: non trovate.** I nastri del modello restano [S].
- Uniche proporzioni documentate, tedesche e contro i palloni [F-d] R27: Schleich, un'arma a ordinarie e l'altra al fosforo; Roth, quattro al fosforo e una perforante a sinistra, il contrario a destra.
- Le incendiarie inglesi erano riservate a dirigibili e palloni [F-e]; a volte il pilota portava un'autorizzazione scritta [F-d].
- Pomeroy, Brock e R.T.S. furono per un periodo vietate nelle armi sincronizzate: rischio per l'elica e scoppio nella camera calda [F-d] R27.
- **Conseguenza [S]:** l'incendiaria 1 su 7 nel nastro **normale** dell'Hanriot non è documentata. Meglio offrirla come nastro da pallone, con il rischio di accensione prematura.

---

## 3. Effetti terminali

### 3.1 Penetrazione

Tabella del Field Service Pocket Book, riletta sull'immagine [F] F13. La seconda colonna è un manuale americano, palla S tedesca a 200 iarde [F] R33.

| Materiale | .303, massimo | Palla S, 200 iarde | σ per il modello [C] |
|---|---|---|---|
| Acciaio duro | 7/16″ a 30 iarde (cifra poco leggibile) | — | 4,54 GPa (già c'è) |
| Acciaio dolce | 3/4″, 19 mm | 3/8″ | 2,28 GPa (già c'è) |
| Ghiaietto | 6″, 152 mm | 6″ | 326 MPa, ρ 1.800, Cd 0,4 |
| Carbone | 9″, 229 mm | — | 228 MPa, ρ 1.300, Cd 0,3 |
| Mattoni, malta di cemento | 9″, 229 mm | 9″ | **207 MPa**, ρ 1.900, Cd 0,3 |
| Mattoni, malta di calce | 14″, 356 mm | 14″ | **115 MPa**, ρ 1.800, Cd 0,3 |
| Gesso | 15″, 381 mm | — | 98 MPa, ρ 2.000, Cd 0,3 |
| Sabbia fra tavole o in sacchetti | 18″, 457 mm | 24″ in sacchetti, 30″ sciolta | **100 MPa**, ρ 1.600, Cd 0,2 |
| Quercia, lungo vena | 38″, 965 mm | 38″ | 36,6 dà 1.187 mm: alzare |
| Terra non battuta | 40″, 1.016 mm | 50″ | 22,9 dà 1.175 mm |
| Abete, lungo vena | 58″, 1.473 mm | 58″ (pioppo) | 24,4 dà 1.797 mm: alzare |
| Argilla grassa | 60″, 1.524 mm | 60″ | 9,2 MPa, ρ 1.900 |
| Torba | 80″, 2.032 mm | 80″ | 16 MPa, ρ 700 |

- Formula [C]: `P = ln(1 + v²/a)/k`, `a = σ/r`, `k = 2rA/m`, `r = ½ρCd`, con 744 m/s, 11,28 g, Ø 7,9 mm. Densità e Cd dei materiali nuovi sono [S]; σ è risolta su quelle.
- 150 colpi concentrati aprono un muro di mattoni da 9 pollici a 200 iarde [F] F13. Nel modello può essere un danno cumulato.
- **Le palle veloci penetrano meno in sabbia, mattoni e legno da vicino che a media distanza** [F] F13. Il modello fa il contrario: sempre di più con la velocità. A bruciapelo la palla si rovescia o si schiaccia.
- Terra battuta: resiste **meno** di quella sciolta [F] F13.
- Sacchetto pieno 20×10×5 pollici, circa 60 libbre [F] R34. Messo di testa (508 mm) ferma la palla, messo di fianco (254 mm) no [C sui 457 mm].
- Copertura [F] R33, R34: contro le pallette, tavole da 2 pollici e 12 di terra. Contro il 3 pollici, 4 piedi di terra su legname robusto. Contro obici sotto i 6 pollici, 8 piedi.

### 3.2 Tela, longheroni, cavi, tubi

- **Non ho trovato prove d'epoca su longheroni forati, cavi tranciati, tubi colpiti o fusoliere di compensato colpite.** Le leggi del modello restano [C/S].
- Tavole di Douglas forate: la posizione del foro conta quanto il diametro, e pesa di più vicino al lembo teso [F-e] R35.
- Perdita di momento d'inerzia, sezione piena 26×80 mm, foro reso largo 11,8 mm (1,5 d) [C, `ΔI/I = (bd³/12 + b·d·y²)/(bh³/12)`]:

| Foro | Perdita |
|---|---|
| orizzontale, al lembo | 32 % |
| orizzontale, a un quarto d'altezza | 11 % |
| orizzontale, sull'asse neutro | 0,3 % |
| verticale, nel mezzo della larghezza | 45 % |

- Un colpo dall'alto o dal basso è quindi molto peggiore di uno di fianco a mezza altezza. Verificare che `morso()` distingua i due casi.
- Cavo da 2,7 mm: larghezza utile per toccarlo 10,6 mm [C, 2,7 + 7,9]. Quale parte dei contatti lo tranci non è documentata.
- Tela verniciata: la vernice alza più la resistenza a trazione che quella allo strappo [F-e]. Quindi una tela tesa e forata si lacera più facilmente di quanto dica la sua trazione [S].

### 3.3 Serbatoi e incendio

- Perdita da un foro [C, `Q = 0,6·A·√(2(gh + p/ρ))`, ρ = 720]:

| Foro | battente 0,1 m | 0,3 m | 0,6 m | con 0,2 bar d'aria |
|---|---|---|---|---|
| 7,7 mm | 2,4 l/min | 4,1 | 5,8 | 12,7–13,8 |
| 6,5 mm | 1,7 l/min | 2,9 | 4,1 | 9,1–9,8 |

  È la stessa formula di `impianti.cpp:43`. Un serbatoio in pressione si vuota da due a cinque volte più in fretta di uno a gravità.
- Il foro d'uscita è il problema maggiore: con una palla rovesciata è lungo 2,5–3 pollici (64–76 mm) [F-e] R36. Nel modello `foro_lungo()` arriva a 3,9 calibri, circa 28 mm: raddoppiarlo per l'uscita dal serbatoio [S].
- Benzina: infiammabilità 1,4–7,6 % in volume (avio 1,3–7,1); punto d'infiammabilità circa −43 °C; autoaccensione 246–280 °C, avio circa 440 [F-e].
- **Vapore nel serbatoio [C su S].** Con tensione di vapore 48 kPa a 37,8 °C e `p = 48·exp(−3600(1/T − 1/310,9))`, la miscela all'equilibrio è infiammabile solo fra −36 e −6 °C al livello del mare, −40 e −11 a 2.000 m, −43 e −16 a 4.000 m. Più caldo: troppo ricca per bruciare. Quindi un serbatoio chiuso d'estate scoppia di rado; a prendere fuoco è la benzina che esce e si mescola all'aria. D'inverno in quota lo scoppio interno diventa possibile. La benzina del 1918 poteva essere diversa.
- Nessuna percentuale d'epoca di accensione per colpo. Le probabilità del modello restano [S].
- **Taratura d'insieme.** Un blog ha contato i rapporti di combattimento di sei fonti [F-d] R37, 580 casi: fuoco 86 (15 %), ali staccate 25 (4 %), pilota colpito con certezza 18 (3 %) [C sulle sue cifre]. Fra 75 aviatori americani prigionieri: motore o benzina 42 (56 %), cavi di comando 4 (5 %). I prigionieri sono sopravvissuti, quindi fuoco e cedimenti sono sottostimati. È il miglior termine di confronto per il totale degli abbattimenti simulati.

### 3.4 Persone

- Soglia di ferita usata dagli eserciti: 8 mkg, 78,5 J (58 ft·lb), da Rohne, 1896 [F-e] R38. Le tavole americane del 1944 la usano ancora [F] R39.
- Pelle: circa 70 m/s per perforarla [F-e] R40; con una sfera di piombo da 11,25 mm e 8,5 g, 46 m/s danno solo una contusione [F-e]. Osso: 60 m/s nei manuali, ma 200 (corticale) e 120 (spugnoso) con sfere d'acciaio su ossa umane [F-e]. Contraddizione aperta.
- Velocità che corrisponde a 79 J [C, `√(2E/m)`]: 325 m/s per 1,5 g; 229 per 3 g; 162 per 6 g; 120 per una palletta da 11 g.
- La Mk VII si rovesciò nel 63 % delle ferite nelle prove del 1911 [F] R41. Il Carcano a palla tonda resta stabile per almeno 13,5 cm [F] R9.
- Carcano, prove americane [F] R9: 580 m/s all'ingresso e 542 dopo 13,5 cm di gelatina; torace di capra −81 m/s; polso −25 m/s; 72,5 cm di gelatina attraversati.
- Energia ceduta [C]: **464 J** al torace, **151 J** al polso, su 1.815. Con le soglie di `corpo.cpp` (380 grave, 140 ferita) il torace risulta grave e il polso ferita: coerente.
- Il modello (carne: ρ 1050, σ 1,2 MPa, Cd 0,20) dà 554 m/s dopo 13,5 cm contro 542 misurati [C].
- **Proposta [S su F]:** ribaltamento diverso per tipo. Mk VII: probabilità circa 0,63 nel tronco. Palle tonde da 6,5 e 8 mm: circa 0,2.

### 3.5 Motori, radiatori, autocarri

Nessuna prova trovata oltre alle fonti già usate nei dossier.

---

## 4. Granate, shrapnel, bombe, onda d'urto

### 4.1 Shrapnel

| Dato | 3 pollici americano | Ehrhardt | Modello |
|---|---|---|---|
| Pallette | 252 da 10,8 g, circa 12,7 mm | 285 da 8,9 g | 300 da 11 g |
| Velocità aggiunta | **83,5 m/s** (274 ft/s) | 76–91 m/s | 46 m/s |
| Velocità rimanente a 6.500 iarde | 221 m/s, 22 s di volo | | |

- Tutto [F] R42. Pallette efficaci fino a 250–300 iarde dallo scoppio; rosa a terra circa 20 × 250 iarde.
- 1/e di velocità [C, `L = 2m/(ρCdA)`]: 139–155 m con Cd 0,9–1, circa 280 m con Cd 0,5 (sotto Mach 0,7). Il valore di 150 m va bene vicino allo scoppio, è corto quando la palletta è lenta.
- Verifica [C]: da 304 m/s ai 120 m/s della soglia di ferita passano 140–260 m, cioè 150–285 iarde. Combacia con la fonte. Con 46 m/s se ne perdono circa 20–37 m.
- Pezzi e cariche austriache e italiane: non trovati. L'83,5 vale per il 3 pollici.

### 4.2 Granata esplosiva da 75–80 mm

- Granata comune americana da 3 pollici: 372 g di esplosivo su circa 6,8 kg (5,5 % [C]); effetto molto locale [F] R42.
- 75 mm del 1936: circa **5.000 frammenti in tutto** raccolti ai pannelli; velocità medie circa 820–920 m/s [F-e], da un rapporto americano visto solo in estratto. Le 520 «utili» del modello sono il 10 %, plausibile: la massa media dei 5.000 è circa 1 g o meno [C su S].
- Raggio letale circa 28 piedi, 8,5 m, per il 75 [F-d], senza condizioni di prova.
- Tavola 1944, granate da 4 pollici [F] R39: due lobi laterali di 75–150 iarde, larghi 10–25; parte efficace subito circa un ottavo del lobo vicino. Sostiene la scelta del modello: schegge soprattutto di fianco.

### 4.3 Schegge a terra: densità e velocità

Bomba a frammentazione da 20 libbre AN-M41, 1944, schegge oltre 58 ft·lb [F] R39. Colonne in metri, probabilità e totali [C]: `P = 1 − exp(−0,5 m² · densità)`, totale su sfera uniforme.

| Distanza | Schegge/m² | P di ferita, uomo in piedi | Totale equivalente |
|---|---|---|---|
| 6,1 m | 4,6 | 90 % | 2.170 |
| 9,1 m | 1,9 | 61 % | 1.970 |
| 12,2 m | 0,98 | 39 % | 1.840 |
| 15,2 m | 0,59 | 26 % | 1.730 |
| 24,4 m | 0,20 | 10 % | 1.500 |
| 30,5 m | 0,12 | 6 % | 1.400 |
| 45,7 m | 0,043 | 2 % | 1.130 |
| 61 m | 0,019 | 1 % | 900 |

- La Cooper ha peso simile ma ghisa e amatolo: meno schegge e più grosse [S]. È un limite superiore ragionevole.
- Raggio al 50 % per un uomo in piedi [C]: 10,7 m con 2.000 schegge, 4,9 m con le 420 del modello.
- **Frenata [C]**, area media 1,5·(m/ρ)^(2/3), Cd 1,2: 1/e in 36 m (1 g), 52 (3 g), 59 (4,5 g), 77 (10 g), 97 (20 g). `contraerea.cpp`, con 340·m^(1/3), dà 34, 49, 56, 73, 92: ottimo accordo. `terra.cpp` invece manda le schegge nella legge delle pallottole:

| Scheggia da 4,5 g partita a 600 m/s | 10 m | 30 m | 60 m | 100 m | 200 m |
|---|---|---|---|---|---|
| `terra.cpp` oggi | 593 | 581 | 562 | 538 | 482 |
| calcolo | 507 | 361 | 218 | 111 | 20 |

  A 60 m l'energia è 6,6 volte troppa. Rimedio: dare a ogni proiettile il suo k, con `k = 1/(340·m^(1/3)) · ρ/ρ0` per le schegge. I due errori (poche schegge, troppo veloci) in parte si compensano: vanno corretti **insieme**.

### 4.4 Bombe

- Cooper «da 20 libbre»: 24 libbre in tutto (10,9 kg), 4 di amatolo 80/20 oppure 4 libbre e 9 once di 40/60; parete 5/16″, 8 mm [F-e] R43. Esplosivo 1,8–2,1 kg, **17–19 %** [C].
- PuW 12,5 kg tedesca: a frammentazione, 750 × 90 mm [F-e]. Carica non trovata.
- **Bombe austriache e italiane da 5–25 kg: carica, cratere e raggio non trovati.** I 10 kg del modello restano [S].
- Crateri, bomba da 100 libbre del 1944, profondità × diametro in piedi [F] R39:

| Terreno | spoletta ritardata | istantanea |
|---|---|---|
| argilla | 6 × 20 | 1 × 3 |
| sabbia | 4 × 15 | 1 × 4 |
| gesso duro | 4 × 15 | 1 × 1 |

- Ridotti con la radice cubica dell'esplosivo (4 libbre contro circa 54 [S]: fattore 0,42) [C su S]: una Cooper ritardata in argilla fa un cratere di circa 0,8 × 2,6 m; istantanea circa 0,13 × 0,4 m. **La spoletta conta più del peso**: contro uomini e aerei a terra quella istantanea lascia quasi solo una macchia e una rosa di schegge.

### 4.5 Onda d'urto

- Morte per la sola pressione, 50 %: 430 psi, 2.965 kPa. Entro 8 piedi (2,4 m) per la bomba da 100 libbre, 3 (0,9 m) per la granata da 4 pollici [F] R39. Per una bomba da 10 kg l'onda d'urto da sola uccide solo quasi a contatto: uccidono le schegge.
- Timpano circa 34–35 kPa; polmone 55 o 100 kPa secondo la fonte; vetri circa 1 kPa; casa di legno danni gravi da 7–14 a 35 kPa [F-e]. Aerei non protetti distrutti oltre circa 69 kPa, carro merci di legno molto danneggiato a 28 kPa [F-e].
- **Soglie per tela verniciata: nessuna.** Quelle del modello (tela 6→60 kPa, struttura 30→180, longheroni 20→90) stanno nell'intervallo, ma restano [S]. Le soglie pubblicate vengono da onde lunghe: con meno di 2 kg di esplosivo la spinta dura pochi millisecondi e a pari pressione rompe meno.
- Raggio [C, Sadovskij 85/300/800]:

| Esplosivo | 100 kPa | 35 kPa | 14 kPa | 6 kPa |
|---|---|---|---|---|
| 0,8 kg | 2,7 m | 4,7 | 8,5 | 16,2 |
| 1,8 kg (Cooper) | 3,5 m | 6,1 | 11,1 | 21,3 |

---

## 5. Materiali e strutture

### 5.1 Legno

| Legno | Dato | Fonte |
|---|---|---|
| Abete, 15 % di umidità | 27 lb/ft³ (432 kg/m³); limite elastico 35,2 MPa; rottura 54,5 MPa | [F] R44 |
| Frassino | circa 53 e 88 MPa (testo guasto dalla scansione, incerto) | [F] R44 |
| Frassino verde | rottura 68,4 MPa; schiacciamento 29,1; E 9,8 GPa | [F] R45 |
| Densità | abete Sitka 26–33 lb/ft³, frassino 40–50, betulla circa 44 | [F] R46 |

**Umidità [F] R45, abete:**

| Umidità | Schiacciamento | Flessione, limite elastico |
|---|---|---|
| verde, 30 % | 20,9 MPa | 23,2 MPa |
| 10 % | 42,2 | 44,5 |
| 8,1 % | 52,5 | 57,9 |
| 3,9 % | 64,4 | 70,1 |

- Trazione e rigidezza cambiano poco: E secco/verde 1,43, schiacciamento 3,71.
- Il legno **secco** cede di colpo, per scheggiatura e trazione. Quello **umido** cede a poco a poco, per compressione [F] R45. Utile per suoni, avvisi e tempo di reazione.
- Un carico applicato di colpo raddoppia lo sforzo [F] R45. Il frassino regge però di più all'urto: limite elastico 80,7 MPa contro 35,7 statico [F].
- Il freddo indurisce; sopra i 60 °F l'abete umido perde lo 0,32 % per °F allo schiacciamento [F] R45.
- Limite elastico del legno circa 45 % della rottura, dato usato in Germania [F] R47. Quindi un'ala da 6,8 g comincia a deformarsi per sempre intorno a 3–4,4 g [C: 6,8 × 0,45 secondo Hoff; 6,8 × 35,2/54,5 secondo Pomilio].
- **Proposta [C su F]:** fattore di umidità sulla resistenza a compressione: 1,0 al 12 %, circa −5 % per ogni punto in più (la tabella dà fra 3,5 e 11 % a punto, di più nel legno molto secco).
- Compensato di betulla per aerei, resistenza d'epoca: non trovata. Moderno: circa 41 MPa e 34 nelle due direzioni [F-e].

### 5.2 Fili, cavi, tubi

| Filo d'acciaio, Ø | Carico minimo | Con attacco al 68 % [C] |
|---|---|---|
| 4,11 mm | 20,0 kN | 13,6 kN |
| 2,59 mm | 8,9 kN | 6,05 kN |
| 1,63 mm | 3,7 kN | 2,5 kN |
| 1,02 mm | 1,5 kN | 1,0 kN |

- Carichi [F] R44. Trefolo 7×19: 1/8″ 8,9 kN, 1/4″ 31 kN.
- **L'attacco è il punto debole.** Tiranti in corda di pianoforte: in media il 68 % del filo; nell'80 % dei casi si sfila l'estremità dal manicotto, nel 20 % si spezza il filo [F] R46. Altri attacchi della stessa fonte: 93 % per un filo pieno da 3/16″, 83–89 % per trefoli, circa 85 % con redancia impiombata.
- Per il modello: un filo da 2,6–2,7 mm vale circa 6 kN, non 9. Il minimo di 4,5 kN di `struttura.cpp` è prudente ma dello stesso ordine.
- Piastrine d'acciaio 35–50 tonnellate per pollice quadrato, 540–770 MPa [F] R46, [C].
- Montanti in tubo d'acciaio, Eulero: coefficiente 10 teorico, 8 in uso, E = 207 GPa, valido da l/d ≥ 60 [F] R44.
- Montante d'abete a sezione ellittica 28×85 mm, 1,35 m, incernierato: `P = π²EI/L²` con E = 11 GPa [S] dà circa 5,5 kN [C]. Cede di colpo, e un foro che toglie rigidezza a metà altezza pesa più di uno vicino agli attacchi.

### 5.3 Tela

- Specifica americana del 1917: 70–80 libbre per pollice (12,3–14 N/mm), 4–4,5 once per iarda quadrata; verniciata circa 6 [F] R48.
- Vernice: peso +30 %, resistenza +20–30 % [F] R44.

### 5.4 Coefficienti di carico e prove a sabbia

| Aereo o norma | Caso A (richiamata) | Altri casi | Fonte |
|---|---|---|---|
| Germania 1915 | circa 4,5 | | [F] R47 |
| Germania 1918, classe V (fino a 1.200 kg) | **5,0** | B 3,5; C 2,0; D 3,0 | [F] R47 |
| idem, altra versione | 5 nel 1916, **6,5 nel 1918** | | [F-d] R49 |
| Germania 1918, classe IV | 4,5 | B 3,0; C 2,0; D 2,5 | [F] R47 |
| Fokker Dr.I, agosto 1917 | **7,92**, 7,75 o 5,0 secondo chi cita | B 3,5; C 2,5 | [F-d] R49 |
| Halberstadt D.II | 5,78 | | [F-d] R49 |
| Sopwith Triplane | longherone ant. 5,54, post. 4,74 | | [F-d] R49 |
| SPAD VII | 7,9 | | [F-d] R50 |
| D.H.5, 1917 | 7,46 | | [F-e] |
| Hanriot HD.1 | 6,8 (4,5 limite) | picchiata 418 km/h | **calcolo privato**, R51 |
| Albatros D.III | 6,8 (4,5 limite) | picchiata 410 km/h | **calcolo privato**, stesso autore |

- **Hanriot HD.1: nessuna prova statica trovata.** L'Oeffag ordinò il D.III dopo una prova statica riuscita dell'ala inferiore [F] R5, ma il coefficiente non è dato.
- Manovre reali: S.E.5a in finto combattimento fino a 4 g, 3 comuni; gran volta 3,8 [F-d] R50.
- Prova a sabbia [F] R44: aereo rovesciato, inclinato del 25 %, sacchetti fino a 25 libbre, gradini 3, 4, 5… con scarico e lettura delle frecce a ogni gradino. Coefficienti di Pomilio: carrello 5–6, elica 4–5, cavi 5,9–14.

### 5.5 Cedimenti noti in volo

- **Albatros D.III.** Rotture il 23 e 24/1/1917; volo sospeso il 27; ripreso il 19/2 con l'ala rinforzata. Le prove statiche erano passate: il longherone unico era troppo arretrato e l'ala **si torceva** in picchiata [F] R22. L'Oeffag usò centine e solette più spesse e quasi risolse [F] R22, R5.
- Nelle prove tedesche d'inizio 1917 le centine cedevano davanti al longherone; ali rinforzate al 102, 111 e 150 % del richiesto [F-e].
- Per il modello: la debolezza del D.III tedesco è **torsionale e cresce con il quadrato della velocità**, non un g più basso. L'Oeffag 153 è più robusta. Il «7,0 g» [S] può restare; il flutter dal 70 % di q è giusto per il tedesco e severo per l'Oeffag.
- **Fokker Dr.I.** Almeno nove cedimenti, due mortali: bordo d'attacco e fissaggio della tela, alettoni, lavorazione, umidità [F-d] R49. Conferma il peso di umidità e fattura.
- Allentamento e fatica delle tiranterie: nessun dato numerico.

---

## 6. Contraddizioni aperte

1. V0 della Schwarzlose: 572 contro 600–625 m/s.
2. Cadenza della M7/12: 350–430 contro 500–580.
3. V0 della Fiat-Revelli: 634, 660–680 o 800 m/s. L'800 è probabilmente della perforante leggera [S].
4. Mk VII a 100 iarde: 2.200 contro 2.260 ft/s.
5. Buckingham VII.B: 250 contro 350 iarde.
6. Sabbia: 18 pollici contro 24–30. Terra: 40 contro 50.
7. Caso A tedesco nel 1918: 5,0 (Hoff, 1922) contro 6,5 (forum). Hoff è la fonte migliore.
8. Fokker Dr.I: 5,0, 7,75 o 7,92.
9. Soglia dell'osso: 60 contro 120–200 m/s. Soglia del polmone: 55 contro 100 kPa.
10. Attacco dei tiranti: 68 % contro 83–93 %, secondo il tipo.
11. Carica della Cooper: 4 libbre contro 4 libbre e 9 once, secondo l'amatolo.
12. Il 6,5 Carcano misurato a 60–70 iarde dà un k fino a una volta e mezzo quello calcolato dal coefficiente balistico (0,0015 sui primi 200 m): sospetta la V0 nominale.

## 7. Che cosa non ho trovato

- Mescolanze dei nastri e distanza di regolazione sul fronte italiano.
- Dispersione misurata di armi montate su aerei.
- Frequenza degli inceppamenti; tempi per rimediare in volo; surriscaldamento di canne ad aria.
- Colore delle traccianti; portata e carica delle 6,5 italiane speciali.
- Prove su longheroni, cavi, tubi e compensato colpiti; strappo della tela dai fori.
- Prove su motori, radiatori, autocarri.
- Percentuali d'accensione per colpo.
- Carica, cratere e raggio delle bombe austriache e italiane; pallette e carica dei loro shrapnel.
- Soglia di pressione per la tela.
- Prova statica dell'Hanriot HD.1; coefficiente dell'Oeffag.
- Fatica e allentamento delle tiranterie.

Dove cercare a mano: *Flying Guns: World War I* (Williams e Gustin); Varriale, *Austro-Hungarian Albatros Aces*; il manuale «La mitragliatrice FIAT da aviazione»; Air Ministry, *Details of Aerial Bombs*, 1918 (bulletpicker, troppo grande per lo strumento usato); *Handbook of Ordnance Data*, 1918.

## 8. Limiti della raccolta

- Le voci [F-e] non sono verificate sulla pagina: non usarle come citazione.
- R39 è del 1944 e descrive ordigni moderni: vale come ordine di grandezza.
- R47 e R48 sono rapporti NACA letti su copie di archive.org che derivano da NTRS, sito indicato fra quelli da non tentare. Un terzo rapporto (Doolittle, accelerazioni in volo) è stato rifiutato dal controllo dei permessi e non è stato cercato altrove.
- Saltati per blocco, errore o tempo scaduto: Gunboards, UNT Digital Library, fpl.fs.usda.gov, research.fs.usda.gov, simhq.net, battlefront.com, usni.org, wikiwand, achh.army.mil, skybrary, biblioteca del Ministero della Difesa francese.

## 9. Fonti

- R1 https://en.wikipedia.org/wiki/.303_British
- R2 https://vickersmg.blog/the-guns/ammunition/303-inch/
- R3 https://api.parliament.uk/historic-hansard/commons/1908/oct/15/muzzle-velocity-of-british-and-foreign
- R4 https://en.wikipedia.org/wiki/8%C3%9750mmR_Mannlicher
- R5 Varriale, *Austro-Hungarian Albatros Aces of World War 1*, anteprima dell'editore: https://api.pageplace.de/preview/DT0400.9781849087483_A24195592/preview-9781849087483_A24195592.pdf
- R6 https://munizioni.eu/italiane2/13-italiane/23-le-8-x-50-r-italiane.html
- R7 https://personal.stevens.edu/~gliberat/carcano/ammo/history.html
- R8 https://bulletin.accurateshooter.com/tag/barrel-length-velocity
- R9 https://www.jfk-assassination.net/russ/testimony/olivier.htm
- R10 http://www.milsurps.com/threads/63091/ ; il valore 0,467 da un estratto di https://smallarmsreview.com/?p=47337
- R11 https://gutenberg.org/files/56395/56395-h/56395-h.htm
- R12 https://api.parliament.uk/historic-hansard/written-answers/1912/mar/01/british-and-foreign-bullet-ammunition
- R13 https://gutenberg.org/cache/epub/72736/pg72736-images.html
- R14 https://theaerodrome.com/forum/threads/machine-gun-convergence-or-not.14841/
- R15 https://dingeraviation.net/machineguns/aircraftmguns.htm
- R16 http://www.theaerodrome.com/forum/archive/index.php/t-41874.html e t-41918.html
- R17 https://smallarmsreview.com/?p=13357
- R18 https://www.americanrifleman.org/content/the-overlooked-austrian-the-schwarzlose-m1907-machine-gun/
- R19 https://en.wikipedia.org/wiki/Synchronization_gear
- R20 https://theaerodrome.com/forum/threads/gun-jams.6903/
- R21 https://theaerodrome.com/forum/threads/machine-gun-jamming.68985/
- R22 https://en.wikipedia.org/wiki/Albatros_D.III
- R23 https://nvlpubs.nist.gov/nistpubs/nbstechnologic/nbstechnologicpaperT191.pdf
- R24 https://sites.google.com/site/britmilammo/-303-inch/-303-inch-tracer
- R25 https://sites.google.com/site/britmilammo/-303-inch/-303-inch-incendiary
- R26 https://sites.google.com/site/britmilammo/-303-inch/-303-inch-explosive
- R27 https://theaerodrome.com/forum/threads/explosive-bullets.30091/
- R28–R32 munizioni.eu, cartella `/italiane2/18-italiane/6-5-x-52-mannlicher-carcano/tipi/`: `68-perforanti.html`, `61-explo.html`, `63-incendiarie-bts.html`, `75-traccianti.html`, `324-traccianti-3.html`
- R33 https://gutenberg.org/cache/epub/58396/pg58396-images.html
- R34 https://www.gutenberg.org/ebooks/61519.html.images
- R35 https://research.fs.usda.gov/treesearch/8562 (solo estratto)
- R36 https://www.usni.org/magazines/proceedings/1946/february/story-self-sealing-tank (solo estratto)
- R37 https://climbinghigher.wixsite.com/climbinghigher/post/pick-your-poison-an-exploration-of-how-ww1-aircraft-were-most-often-destroyed-in-combat
- R38 https://www.sciencedirect.com/science/article/abs/pii/S0379073817301573 (solo estratto)
- R39 Marina USA, 9/5/1944: https://www.ibiblio.org/hyperwar/NHC/NewPDFs/USN/USN%20Manuals%20and%20Reports/USN.Perf.Bombs.Project.v.Shore.Installations.1944-05-09.pdf
- R40 https://pubmed.ncbi.nlm.nih.gov/7304523/ (solo estratto)
- R41 https://jmvh.org/?p=9873
- R42 https://gutenberg.org/cache/epub/71954/pg71954-images.html
- R43 https://www.wikiwand.com/en/articles/Cooper_bombs (solo estratto)
- R44 Pomilio, 1919: https://archive.org/stream/airplanedesignco00pomirich/airplanedesignco00pomirich_djvu.txt
- R45 Record: https://www.gutenberg.org/files/12299/12299-h/12299-h.htm
- R46 Camm: https://www.gutenberg.org/cache/epub/73566/pg73566-images.html
- R47 Hoff, NACA Report 143: https://archive.org/stream/NASA_NTRS_Archive_19930091208/NASA_NTRS_Archive_19930091208_djvu.txt
- R48 NACA Report 22: https://archive.org/stream/NASA_NTRS_Archive_19930091049/NASA_NTRS_Archive_19930091049_djvu.txt
- R49 https://theaerodrome.com/forum/threads/fokker-dr-1-wings-still-unsafe-even-after-modifications-following-gontermanns-crash.74358/
- R50 https://theaerodrome.com/forum/threads/a-load-on-loads.13979/
- R51 https://aircraftinvestigation.info/airplanes/Hanriot_HD.1.html
- Estratti senza sigla (soglie di pressione, benzina, Fiat-Revelli, PuW, prove americane del 75 mm): solo dai risultati di ricerca, pagina non aperta.
