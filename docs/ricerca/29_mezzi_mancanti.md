# 29. Che cosa manca al fronte: aerei, mezzi, strutture

> **Fatti dopo questa ricognizione (27/12/2026):** Phönix D.II e D.IIa ([dossier 31](31_phonix_d2.md)), ambulanza Fiat 15 ter e ospedale da campo ([32](32_sanita.md)), Nieuport 11 ([33](33_nieuport11.md)), Pomilio PE ([40](40_pomilio_pe.md)), R.E.8 ([41](41_re8.md)). Il resto della graduatoria vale ancora.

Ricognizione del 26/12/2026 per *Ali di Rame*. Teatro: Piave, Montello, Grappa, pianura veneta, autunno 1917 – 4 novembre 1918. Nessun file del progetto è stato toccato.

**Come leggere le fonti**

- **[L]** pagina aperta e letta. La lettura passa da un estrattore automatico: prima di mettere una cifra in una scheda va ricontrollata sulla pagina.
- **[E]** visto solo nell'estratto di una ricerca: più debole.
- **[W]** solo Wikipedia. **[P]** dossier già nel progetto, con le sue fonti.
- **[S]** stima o giudizio mio. **Non trovato** = cercato e non trovato, non «inesistente».

Fatica: *piccola* (variante o riuso di pezzi già nel motore), *media* (un modello nuovo su schema esistente), *grande* (chiede anche un sistema nuovo). È un giudizio [S], senza tempi.

---

## 1. Che cosa c'è già

### 1.1 Con un modello proprio

| Cosa | Prova |
|---|---|
| 13 schede d'aereo: Hanriot HD.1, SPAD VII, SPAD XIII (in chiusura), Camel, SAML S.2, Caproni Ca.3; Albatros D.III (Oef.) 153, Aviatik D.I, Phönix D.I e C.I, Brandenburg C.I diurno e notturno, UFAG C.I | `data/aerei/*.toml` |
| 3 mezzi con pezzi e serventi: Fiat 18 BL, autocannone 75/27 C.K. su Itala X, 8 cm M 5/8 M.P. | `data/mezzi/*.toml`, `engine/grafica/src/figura_mezzo.cpp` |
| Palloni Drachen e Avorio-Prassone, col verricello; passerella su barche; nido di mitragliatrice | `engine/nucleo/include/nucleo/bersagli.hpp`, `engine/grafica/src/figura_guerra.cpp` |
| Campo: hangar di tela, tenda per aereo, baracca, manica a vento, fusti, casse, cavalletti, cataste | enum `Arredo` in `engine/nucleo/include/nucleo/campo.hpp`, `engine/grafica/src/figura_campo.cpp` |
| Retrovie: tende coniche e teli bassi, piazzola con pezzo, piazzola finta, rete, ricovero interrato, cataste di munizioni, carro, vagoni (chiuso, pianale, cisterna), locomotiva a tre assi | `engine/nucleo/src/retrovie.cpp`, `figura_campo.cpp` |
| Case, stalle, rustici, chiese, campanili, ruderi | `campo.hpp` (`Foggia`), `engine/grafica/src/campagna.cpp` |
| Proiettori | `engine/nucleo/src/fari.cpp`, `engine/grafica/src/notte.cpp` |
| Fanti, artiglieri, autieri, piloti, avieri | `figura_uomo.cpp`, `7uomini.voci` |

### 1.2 Presenti, ma generici

- **Il pezzo delle batterie** è uno solo per tutti: canna, scudo, due ruote, coda (`piazzola()` in `figura_campo.cpp`). Nessun calibro, nessuna differenza fra le due parti.
- **Il carro** è uno solo e non ha cavalli: sta fermo nei parchi e nei depositi.
- **Il treno** è sempre fermo (`Retro::treno`).
- **Le trincee** sono un tipo di terreno (`Terreno::trincee` in `teatro.cpp`). Non ho trovato né reticolati né camminamenti come oggetti.
- **L'hangar** è un solo tipo per tutti i campi.

### 1.3 Solo nei dati o nei testi

Tipi usati dai reparti del fronte vivo **senza modello**: nell'albo volano, nel cielo no (`data/reparti/piave.toml`).

| Tipo | Reparti che lo usano |
|---|---|
| Pomilio PE | **8**: 22ª, 23ª, 28ª, 36ª, 38ª, 114ª, 118ª, 139ª |
| SP.3 | 5 (tutti a inizio campagna) |
| SIA 7B | 4 |
| RE.8 | 2: 34 e 42 Squadron |
| Phönix D.II | 2: Flik 42/J e 55/J |
| Nieuport 27, SVA 5, Bristol F.2b | 1 ciascuno: 79ª, 87ª, 139 Squadron |

Solo testo:
- Cannone 8 cm M.14 R. (`5contraerea.voci`), senza scheda in `data/mezzi`.
- Reparti tedeschi, francesi e della Marina: assenti, e dichiarati tali in testa a `piave.toml` e in `docs/ricerca/12_fronte_vivo.md` §6.
- «Treno, cavalli e carri, trincee presidiate, teleferiche, palloni» erano l'elenco da costruire di `docs/00_VISIONE.md` §6.1. Palloni, carri e treno fermo sono arrivati.

### 1.4 Assenti del tutto

La ricerca nel motore non dà niente per: cavalli e muli, ambulanze, ospedali come luogo (la parola c'è solo per i feriti dell'albo), motociclette, trattori d'artiglieria, autoblindo, teleferiche, Decauville, idrovolanti, natanti, reticolati, cimiteri. Nessuna presenza civile oltre agli edifici.

---

## 2. Aerei

### 2.1 Già nella lista dei desideri

| Aereo | Chi, quando, quanti | Che cosa cambia nel gioco | Documentazione | Fatica |
|---|---|---|---|---|
| **Pomilio PE** | Nell'estate 1918 circa metà delle squadriglie da ricognizione; 463 PD/PE costruiti nel 1917 e 1.073 nel 1918 [L] [flyingmachines, Pomilio](https://flyingmachines.ru/Site2/Crafts/Craft25548.htm) | Biposto da 250 CV, veloce, che andava anche senza scorta [P, dossier 10]. Guasti al motore, attacchi alari e centraggio difficili | Tabelle e disegni sì; superficie alare in conflitto (44 o 34,5 m²) [P]. Foto della cabina ed esemplari superstiti: non trovati | media |
| **Phönix D.II / D.IIa** | Flik 9, 14, 30, 55, 60, 68/J da maggio 1918; la 43/J lo rifiutò [L] [flyingmachines, Phönix D](https://flyingmachines.ru/Site2/Crafts/Craft25510.htm). 34 D.IIa al fronte il 1° agosto 1918 [P] | Circa 50 kg meno del D.I, sale molto meglio; castelli motore e ali che cedono fino ai rinforzi del luglio 1918: difetto con una data, come l'Aviatik | Disegni di serie in Grosz-Haddow-Schiemer. Nessun D.II superstite; a Stoccolma c'è un D.III [L] | **piccola** (dal D.I) |
| **Ansaldo SVA 5** | 87ª, più le Sezioni SVA 1ª–6ª; 65 finiti a fine 1917; circa 1.245 in tutto [L] [flyingmachines, SVA](https://flyingmachines.ru/Site2/Crafts/Craft32953.htm) | Velocissimo e poco agile: si scappa, non si duella. Ricognizione lontana, Vienna | La migliore della lista: trittici d'epoca e l'originale 11721 a Vigna di Valle [E] [airhistory.net](https://airhistory.net/photo/720373/11721); replica a [Volandia](https://volandia.it/en/velivolo/ansaldo-sva-5/) [E] | media |
| **Gotha G.IV (LVG)** | 39 consegnati, Flik 101–103/G, marzo–settembre 1918, pochi efficienti [P, dossier 10] | Bimotore difettoso: il gioco sarebbe riportarlo a casa | Buone tabelle [P]. Superstiti: dubbi, solo voci [E] | grande |

### 2.2 Altri, valutati ora

| Aereo | Chi, quando, quanti | Che cosa cambia | Documentazione | Fatica |
|---|---|---|---|---|
| **DFW C.V** (tedesco) | Al fronte italiano; 25 DFW nell'attacco a Istrana del 26 dicembre 1917 [L][W] [Istrana](https://en.wikipedia.org/wiki/Air_Battle_on_Istrana). Un C.V della Flieger-Abteilung 2 abbattuto qui [E]. Il dossier 09 ne elenca fra le vittorie di Baracca del novembre 1917 [P] | È il ricognitore tedesco dei mesi di crisi: docile, tangenza 5.000 m. Bersaglio e aereo da volare | Ottima: [flyingmachines, DFW C.V](https://flyingmachines.ru/Site2/Crafts/Craft25583.htm) [L]; fusoliera originale restaurata a [Cracovia](https://muzeumlotnictwa.pl/en/exhibits/dfw-c-v-2/) [L] | media |
| **R.E.8** | 34 Sqn da metà novembre 1917; 42 Sqn a Istrana dal 7 dicembre 1917 [L] [flyingmachines, R.E.8](https://flyingmachines.ru/Site2/Crafts/Craft25546.htm), fino al 14 marzo 1918 [E] [Great War Forum](https://www.greatwarforum.org/topic/32593-raf-squadrons-in-italy/) (forum) | Lento e stabile, fatto per dirigere il tiro. Vite temuta, planata ingannevole, incendio negli urti | Molto buona, con foto di cabina [L]. Esemplare al RAF Museum: la pagina non dice se è originale | media |
| **Nieuport 27** | Circa 100 comprati; nove squadriglie a giugno 1918, sei a ottobre [L] [flyingmachines, Nieuport 27](https://flyingmachines.ru/Site2/Crafts/Craft25463.htm). Il dossier 10 dice circa 200: conflitto. Anche francesi: escadrille 82 a San Pietro in Gu, febbraio 1918 [L] [Méchin](https://flyingmachines.ru/Site2/Arts/Art64147.htm) | Leggero, 120 CV, ala inferiore stretta: agile e fragile. Serve a due nazioni. **Nel gioco**: [dossier 57](57_nieuport27.md) | Buona | media |
| **Bristol F.2b** | Z Flight, poi 139 Sqn dal 3 luglio 1918 [L] [warhistory.org](https://warhistory.org/de/article/the-air-battles-over-the-piave) | Un biposto che combatte da caccia: due posti utili insieme. **Nel gioco**: [dossier 58](58_bristol_f2b.md) | Ottima [L] [flyingmachines, F.2B](https://flyingmachines.ru/Site2/Crafts/Craft25432.htm) | media |
| **AEG G.IV** (tedesco) | Kagohl IV: due esemplari catturati qui, 1110/16 e 1114/16; bombe su Venezia e Padova [L] [flyingmachines, AEG](https://flyingmachines.ru/Site2/Crafts/Craft187628.htm). Uno abbattuto a Istrana [W] | Bombardiere notturno veloce: caccia notturna e difesa di Padova. Più importante del Gotha nell'inverno 1917–18 [S] | Buona: viste di *Flight* 1917. Il 574/18 è in Canada [E] [Ingenium](https://ingeniumcanada.org/artifact/aeg-giv) (pagina non apribile) | grande |
| **Albatros D.V e D.III tedeschi** | Jasta 1, 31 e 39, settembre 1917 – marzo 1918. La 39: 41 vittorie qui; campi di San Giacomo, Roveredo, San Fior [L][W] [Jasta 39](https://en.wikipedia.org/wiki/Jagdstaffel_39), [31](https://en.wikipedia.org/wiki/Jagdstaffel_31), [1](https://en.wikipedia.org/wiki/Jagdstaffel_1) | Poco diverso dal D.III (Oef.); vale soprattutto come presenza | Ottima in generale [S], non cercata qui | piccola–media |
| **Macchi M.5** (idrocaccia): **c'è dalla 2.14** ([dossier 63](63_macchi_m5.md)) | 260ª e 261ª a Venezia; 260ª da novembre 1917, con attacchi a terra a Vittorio Veneto [L][W] [260ª](https://en.wikipedia.org/wiki/260a_Squadriglia). Costruiti: 240, 244 o 348 secondo l'autore [L] [flyingmachines, M.5](https://flyingmachines.ru/Site2/Crafts/Craft25714.htm) | Decollo e ammaraggio in laguna: il volo più diverso da tutti | Buona per dati e disegni; nessun originale documentato, una replica [W] | grande (serve l'acqua) |
| **Brandenburg W.18**: **c'è dalla 2.15** ([dossier 64](64_brandenburg_w18.md)) | 47 costruiti, accettati fra settembre 1917 e febbraio 1918; Trieste [L] [flyingmachines, W.18](https://flyingmachines.ru/Site2/Crafts/Craft30221.htm). Il 4 maggio 1918 uno fu catturato: A.78 o A.91, le fonti non concordano | L'avversario dell'M.5 | Buona | media, dopo l'M.5 |
| **Salmson 2A2** | SAL 22 a Nove, estate 1918 [L] [Méchin](https://flyingmachines.ru/Site2/Arts/Art64147.htm) | Biposto francese moderno | Buona in generale [S]; numeri in Italia non trovati | media |
| **Sopwith 1A2, Dorand AR** | SOP 36, 206, 214, 221; AR 14, 22, 44, 254; Castello di Godego e Verona, novembre 1917 – febbraio 1918 [L] (stesso Méchin) | Lenti; interessano come presenza francese | Buona per il Sopwith [S] | media |
| **SP.4** | 61ª e 62ª; circa 150 costruiti; lanci di agenti [E] [musei.difesa.it, p. 106](https://musei.difesa.it/allegati/The%20Secret%20War%20on%20the%20Italian%20front%20WWI%201915-1918/files/basic-html/page106.html) (gli aerei per informatori, [L]) | Gli informatori già ci sono: darebbe loro l'aereo proprio | Scarsa: disegni quotati non trovati | grande |
| **SP.3** | Cinque reparti del gioco a inizio campagna [P] | Spingente, nessuna difesa dietro: quasi solo bersaglio. **Nel gioco**: [dossier 56](56_sp3.md) | Discreta [P] | media |
| **SIA 7B** | Tolto dal fronte a giugno 1918 [E] [SIA 7b](https://linen.miraheze.org/wiki/SIA_7b); 28 giugno [P] | Veloce, ma perde le ali. **Nel gioco dal 30/12/2026**: [dossier 54](54_sia7b.md) | Discreta | media |
| **Barca K** | 82 costruite, 29 in ottobre 1918 [L] [doppeladler](https://www.doppeladler.com/kuk/seeflieger.htm) | Bombardiere notturno della Marina | Discreta; attività sul basso Piave non trovata | grande |

---

## 3. Artiglieria, contraerea, bombarde, proiettori, mitragliatrici

| Pezzo | Presenza | Perché serve | Documentazione | Fatica |
|---|---|---|---|---|
| **75/27 mod. 1906 e 1911** | 1.931 cannoni in 488 batterie a novembre 1917; 140 batterie perse a Caporetto. Il 1911 fu **il più usato dagli italiani contro gli aerei: 43 batterie a ottobre 1918** [L] [difesa.it](https://www.difesa.it/assets/allegati/66326/italiano.pdf) | Pezzo da campagna e contraereo insieme | Ottima | media |
| **10 cm M.14** (austro-ungarico) | 36 obici da campagna per divisione, sulla carta [L] [austro-hungarian-army.co.uk](https://austro-hungarian-army.co.uk/artyorg.html); l'Italia ne prese 1.222 [E][W] [10 cm M.14](https://en.wikipedia.org/wiki/10_cm_M._14_Feldhaubitze) | Il pezzo tipico «loro»; usato anche da noi come 100/17 | Ottima | media |
| **15 cm M.14** | 20 per divisione, sulla carta [L] (stessa pagina) | Batteria pesante | Buona | piccola, dopo il 10 cm |
| **149/35, 149/12, 105/28** | In uso italiano; dati tecnici nella [tabella Ordnance Society](https://ordnancesociety.org.uk/wp-content/uploads/2016/11/wwi-italian-artillery.pdf) [L]. Numeri al 1918: non trovati | Danno una sagoma alla batteria pesante italiana | Buona | media |
| **102/35 su SPA 9000** | Fra 99 e 105 pezzi, sedici batterie mobili [L][W] [102/35](https://en.wikipedia.org/wiki/Cannon_102/35_Model_1914). Le fonti divergono: cannone pesante da campagna o contraereo [E] | Batteria che spara e scappa | Discreta | media (dal C.K.) |
| **76/45 e 76/40** | 750 e 690 m/s, 6.400 e 5.000 m in quota [L] (Ordnance Society). Batterie nel 1918: non trovate | Contraerea più alta del C.K. (510 m/s, 4.600 m) | Discreta | piccola–media |
| **8 cm M.14 R.** | Già nell'enciclopedia [P]. 154 batterie contraeree austro-ungariche con 299 pezzi, su tutti i fronti [L] (austro-hungarian-army.co.uk; tabella ambigua) | Arriva dove l'M 5/8 non arriva | Buona | piccola (dall'M 5/8) |
| **30,5 cm Škoda col trattore M.12** | 79 pezzi dell'M.11 [E][W] [Škoda 305](https://en.wikipedia.org/wiki/%C5%A0koda_305_mm_Model_1911). Batterie sul Piave nel 1918: non trovate | Bersaglio di grande valore | Ottima, un esemplare a Rovereto [E] | media |
| **Britannici: 60 libbre, 6 pollici** | Cinque Heavy Artillery Group nell'ordine del dicembre 1917 [L] [Long, Long Trail](https://www.longlongtrail.co.uk/?p=2799) | Settore britannico riconoscibile | Buona [S] | media |
| **Bombarda da 240** | Tipi C e L, fatti in Italia [E][W] [240 mm](https://en.wikipedia.org/wiki/240_mm_trench_mortar). 215 assegnate alla sola 6ª armata a ottobre 1918 [L][W] [Vittorio Veneto](https://it.wikipedia.org/wiki/Battaglia_di_Vittorio_Veneto) | Prima linea vista dall'alto | Discreta | piccola |
| **Minenwerfer austro-ungarici** | 4 medi e 4 leggeri per divisione, sulla carta [L] | Come sopra | Tipi e disegni: non trovati | piccola |
| **Proiettori con apparecchio d'ascolto** | Già in gioco. Numeri e modelli: non trovati | – | – | – |

Totali in linea, **in conflitto**: per il Solstizio 5.000 pezzi austro-ungarici contro 4.500 alleati [E] [1914-1918 Online](https://encyclopedia.1914-1918-online.net/article/piave-battles-of/?format=pdf), mentre un giornale del 1918 parla di 7.500 in azione. Per Vittorio Veneto 7.700 circa contro 6.000–6.800 [L][W].

---

## 4. Autoblindo, carri armati, treni armati

| Mezzo | Presenza | Nel gioco | Fatica |
|---|---|---|---|
| **Lancia-Ansaldo 1Z e 1ZM** | 1Z: dieci. 1ZM: 110 ordinati nel 1917, consegnati entro fine 1918 [L][W] [Lancia 1ZM](https://en.wikipedia.org/wiki/Lancia_1ZM). Un'altra fonte: 28 rimaste dopo la ritirata, 88 nuove a ottobre 1918, squadriglie 3ª–15ª, inseguimento finale [E] [weaponsandwarfare](https://weaponsandwarfare.com/?p=18138) (non apribile). 3,7 t, 5,40 × 1,82 × 2,40 m, sei uomini, 60 km/h | Ritirata del novembre 1917, **Solstizio** (il loro impiego più fitto dentro la carta) e inseguimento dal 30 ottobre 1918. **Nel gioco dal 30/12/2026**, dati e correzioni nel [dossier 55](55_lancia_1zm.md): le 1Z sono 37, non dieci | piccola |
| **Panzerautozug 1** (Romfell, Junovicz, prede) | Udine, dal 1° giugno 1918, poco o niente impiego [L][W] [Romfell](https://en.wikipedia.org/wiki/Romfell_armoured_car) | Udine è oltre il bordo est della carta | non conviene |
| **Treni armati della Marina** | Linea adriatica, pezzi di nave [E] [Marinai d'Italia](https://www.marinaiditalia.com/wp-content/uploads/2026/03/RaccontiRicordi_20260304_Un-marinaio-ferroviere.pdf). Numero, calibri, impiego dietro il Piave: **non trovati** | Da non costruire finché non c'è un documento per questo settore | media |
| **Pontoni armati** | *Robusto*, *Valente*, *Tigre*, *Maggiore de Rosa* fra laguna e Piave [L] [Panorama](https://www.panorama.it/la-grande-guerra-delle-chiatte-pontoni-armati-nella-laguna-veneta-1917-18). Date nave per nave: non trovate | Batterie galleggianti nei canali: bersaglio originale | media |
| **Carri armati** | Vedi §8 | – | – |

---

## 5. Trasporti militari

| Mezzo | Presenza | Nel gioco | Documentazione | Fatica |
|---|---|---|---|---|
| **Cavalli e muli, carri attaccati, cucine da campo** | 160.728 quadrupedi già il 28 maggio 1915 [E] [poster di medicina veterinaria](https://storiamedicinaveterinaria.com/wp-content/uploads/2024/06/poster-scopi-militari_def-leggero.pdf); cifra del 1918 non trovata. Cavalleria nell'inseguimento [L][W] | Senza cavalli le colonne sono sbagliate: è il vuoto più vistoso a terra. Si imbizzarriscono, si fermano, bloccano la strada | Modelli dei carri italiani e austro-ungarici: non trovati in rete | media (serve un quadrupede articolato) |
| **Fiat 15 ter** | 8.206 Fiat 15 nel 1918, 710 come ambulanze [E][W, senza fonte] [Fiat 15](https://en.wikipedia.org/wiki/Fiat_15); pagina dell'[Esercito](https://www.esercito.difesa.it/en/History/pagine/fiat-15-ter.aspx) | Autocarro leggero e base dell'ambulanza | Buona | piccola |
| **Ambulanze** | Croce Rossa americana: quattro sezioni durante la battaglia del Piave, poi cinque; 104 ambulanze; 148.224 fra malati e feriti in tutto il servizio [L] [Bakewell, 1920](https://archive.org/stream/storyamericanre01bakegoog/storyamericanre01bakegoog_djvu.txt) | Primo bersaglio **da non colpire**: conta nel rapporto e nella carriera | Buona; le marche non sono nel brano letto | piccola |
| **SPA 9000** | Porta il 102/35 (§3) | – | Discreta | con il 102/35 |
| **Lancia Jota** | Autocarro militare dal 1915 [E][W] [Jota](https://en.wikipedia.org/wiki/Lancia_Jota) | Varietà nelle colonne | Discreta | piccola |
| **Trattori Austro-Daimler M.12 e M.17** | M.12: 40 consegnati, 100 CV, 8 t [L][W] [Austro-Daimler](https://en.wikipedia.org/wiki/Austro-Daimler_artillery_tractors). Uso sul Piave: non trovato | Con il 30,5 | Buona | piccola |
| **Trattori italiani** (Fiat 20, Pavesi-Tolotti) | Non trovato niente di utile | – | – | – |
| **Motociclette Frera e Bianchi** | Frera indicata come primo fornitore del Regio Esercito in un estratto di ricerca, senza pagina certa: da verificare; [Panorama, foto](https://www.panorama.it/lifestyle/motociclette-nella-grande-guerra-la-storia-fotografica) [E] | Portaordini sul campo e in colonna | Buona | piccola |
| **Bersaglieri ciclisti** | Otto battaglioni a Vittorio Veneto; con i lancieri entrarono in città il 30 ottobre [L][W] [Vittorio Veneto](https://en.wikipedia.org/wiki/Battle_of_Vittorio_Veneto) | Inseguimento finale | Buona [S] | piccola |
| **Treni in marcia** | La rete c'è già in `data/teatro/piave.toml` | Il treno esiste: gli manca il moto | – | media |

---

## 6. Civili

| Presenza | Che cosa dicono le fonti | Nel gioco |
|---|---|---|
| **Profughi in colonna** | Due ondate dopo Caporetto; la seconda, novembre 1917 – primavera 1918, circa 250.000 civili dalle terre dietro il Piave [E] [Ermacora, Ca' Foscari](https://iris.unive.it/bitstream/10278/3699537/1/Matteo%20Ermacora_Dopo_Caporetto.%20I%20profughi%20in%20Italia%201917-18.pdf). In totale 630.000 in fuga [E] [Avvenire](https://www.avvenire.it/agora/pagine/disfatta-di-caporetto-1917-civili-in-fuga) | Solo nel novembre–dicembre 1917: carri, buoi, gente a piedi. Mai da colpire |
| **Riva vuota** | Basso Piave sgomberato per ordine tedesco [E] [doppiozero](https://test.doppiozero.com/print/pdf/node/5572); Susegana, Ponte di Piave e Salgareda inabitabili a novembre 1918 [E] [OpenstarTs](https://www.openstarts.units.it/server/api/core/bitstreams/c01f1df8-eeec-4d43-abcf-78b464be85a7/content) | Vicino al fiume **nessun civile**: è già giusto così |
| **Contadini nelle retrovie** | Civili usati come manodopera dagli occupanti [E] [Ermacora, OpenstarTs](https://www.openstarts.units.it/server/api/core/bitstreams/1bcd9ea8-16db-4dc4-a9c5-6b6254eb06c1/content) | Buoi e carri sui campi a più di qualche chilometro dalla linea [S] |
| **Burchi e barche della laguna** | Trasporto per fiumi e canali: oltre 50.000 t al mese a ottobre 1916 [L] [*Il «genio» in guerra*, 1919](https://it.wikisource.org/wiki/Il_%22genio%22_in_guerra) | Traffico su Sile e laguna |
| **Automobili private, tram** | Non trovato niente di preciso per il 1918 | Non costruire per ora |

---

## 7. Strutture e infrastrutture

| Struttura | Che cosa dicono le fonti | Nel gioco | Fatica |
|---|---|---|---|
| **Hangar Bessonneau** | Legno e tela, sei campate: circa 20 × 24 m dentro, 7,7 m d'altezza fuori; anche nove e dodici campate. Uno originale in Italia, Jonathan Collection [L][W] [Bessonneau](https://en.wikipedia.org/wiki/Bessonneau_hangar) | Un secondo tipo di hangar, con misure vere. Quali campi veneti lo avessero: non trovato | piccola |
| **Hangar austro-ungarici** | Un plastico di Pergine 1916 e pochi scatti [E] [iModeler](https://imodeler.com/?p=61872) | Servono fotografie dei campi: ricerca d'archivio | piccola |
| **Ponti militari dell'ottobre 1918** | Piano: otto ponti fra Vidor e Nervesa e undici passerelle fra Onigo e la Priula; quello di Fontana del Buoro finito sotto il fuoco, altri distrutti [L][W] [Vittorio Veneto](https://it.wikipedia.org/wiki/Battaglia_di_Vittorio_Veneto). Corrente e tiro li spezzavano [E] [Archivio di Stato di Torino](https://archiviodistatotorino.beniculturali.it/relazioni-vittorio-veneto/) | C'è solo la passerella. Il ponte per carri e cannoni, costruito campata dopo campata, dà la missione di copertura della notte del 26–27 ottobre | piccola–media |
| **Teleferiche** | 2.170 impianti e 2.300 km in tutta la guerra; 564 impianti a ottobre 1917 [L][W] [Cableways](https://en.wikipedia.org/wiki/Military_cableways_in_the_First_World_War); [Avvenire](https://www.avvenire.it/agora/pagine/teleferiche) [E]. Sul Grappa: numero non trovato | Colli e Grappa sono ancora piatti per la fisica: ha senso **dopo il rilievo** | media |
| **Decauville** | Circa 400 km di binario nell'inverno 1916, trenini di vagoncini [L] (*Il «genio» in guerra*). Circa 200 km all'epoca della ritirata sul Piave [L] [Siena](https://usiena-air.unisi.it/handle/11365/1087860). Tracciati veneti del 1918: non trovati | Collega stazione, deposito e batterie: tradisce la batteria coperta | media |
| **Ospedale da campo** | Villa Correr Pisani a Montebelluna, ospedale n. 184, 50 letti [E] [Walk of Peace](https://www.thewalkofpeace.com/?p=209) (la pagina chiede una verifica anti-robot: non letta) | Villa con tende e grande croce sul tetto [S]: da rispettare. Va insieme all'ambulanza | piccola |
| **Trincee, reticolati, camminamenti** | Oltre 3.000 km di trincee nei primi due anni [L] (*Il «genio» in guerra*) | Oggi sono solo un colore del terreno. Rilievo, filo spinato e uomini darebbero la prima linea vera | media |
| **Stazioni radiogoniometriche** | Tre a gennaio 1918: Dueville, Postioma («Postiama» nella pagina) e Rosà («Rosa») [L] [musei.difesa.it, p. 304](https://musei.difesa.it/allegati/The%20Secret%20War%20on%20the%20Italian%20front%20WWI%201915-1918/files/basic-html/page304.html) | Piccolo bersaglio per missioni di informazione | piccola |
| **Posti fonotelemetrici** | Non trovati per questo fronte e periodo | Non costruire | – |
| **Palloni di sbarramento** | 30 a Venezia a maggio 1918 [E] [Marinai d'Italia, 2015](https://www.marinaiditalia.com/public/uploads/2015_12_17.pdf) | Pericolo per i voli notturni su Venezia; il pallone c'è già | piccola |
| **Posti di ristoro mobili** | 17 della Croce Rossa americana, dal marzo 1918 [L] (Bakewell) | Dettaglio di retrovia | piccola |

---

## 8. Da NON costruire (o non così)

| Che cosa | Perché |
|---|---|
| **Carri armati al fronte** (Schneider, Renault FT, Fiat 2000) | Nessun impiego in combattimento trovato prima dell'armistizio. Uno Schneider **provato** nella zona del Piave dal 1917 [L] [Tank Encyclopedia](https://tanks-encyclopedia.com/ww1-italy-schneider-ca-cd-italian-service/). FT: quattro per valutazione [L] [Tank Encyclopedia](https://tanks-encyclopedia.com/ww1/italy/Italian_ww1_AFV.php), «oltre 100» secondo [Wikipedia](https://en.wikipedia.org/wiki/Tanks_in_the_Italian_Army): conflitto. Fiat 2000: due prototipi, mai in combattimento |
| **Fiat 3000, Fiat-Terni Tripoli** | Dopo la guerra o arrivata troppo tardi [L] (Tank Encyclopedia) |
| **Ansaldo Balilla come caccia comune** | Pochi al fronte e spesso guasti; una sola vittoria, l'8 ottobre 1918 [L] [flyingmachines, Balilla](https://flyingmachines.ru/Site2/Crafts/Craft25448.htm) |
| **Phönix D.III, Brandenburg G.I** | Il primo non arrivò al fronte dell'esercito; il secondo fece una missione nel marzo 1917 [P] |
| **Gotha «tedeschi» su Padova** | Il bombardiere tedesco documentato qui è l'AEG G.IV. I Gotha sono austro-ungarici, da marzo 1918 [P] |
| **Jasta tedesche dopo marzo 1918** | Tutte e tre ripartite [L][W]. Per i **DFW** una fonte dice «fino alla fine delle ostilità» [L]: conflitto aperto |
| **SIA 7B dopo il 28 giugno 1918** | Vietato [P] |
| **Idrocaccia Brandenburg CC nel 1918** | Sostituito dal W.18 entro fine 1917 [L] [flyingmachines, CC](https://flyingmachines.ru/Site2/Crafts/Craft25837.htm) |
| **Lohner L come aereo di prima linea** | Dal 1917 sostituito dalle barche K e passato alla scuola [E]. Dalla 2.15 c'è per la caccia ai sommergibili, che da Parenzo si faceva ancora nell'aprile 1918 ([dossier 65](65_lohner_l.md)) |
| **Monitori *Faà di Bruno* e *Cappellini* sul Piave nel 1918** | Persi o arenati nella tempesta dopo Caporetto, durante il trasferimento ad Ancona [L] (Panorama) |
| **Mortai Stokes italiani al Solstizio** | Distribuiti da metà agosto 1918 [E] |
| **Autoblindo austro-ungariche sul Piave** | In riserva a Udine [L][W] |
| **Dirigibili sul Piave** | Base a Ferrara [E], ma missioni del 1918 su questo fronte non trovate |
| **Bristol del 139 Sqn prima di luglio 1918** | Prima erano la Z Flight, a Istrana: il reparto va datato giusto |

Per Fokker D.VII e Dr.I non ho fatto una ricerca: niente modello senza un dossier.

---

## 9. Graduatoria

Pesi [S]: importanza su questo fronte, differenza nel gioco, documenti, fatica.

| # | Che cosa | Storia | Gioco | Documenti | Fatica | Perché qui |
|---|---|---|---|---|---|---|
| 1 | **Pomilio PE** | alta | media | discreti | media | Otto reparti del fronte vivo sono invisibili senza di lui |
| 2 | **Cavalli e muli, carri attaccati, cucine** | alta | alta | discreti | media | Corregge ogni colonna e ogni parco; serve anche a cavalleria, artiglieria e profughi |
| 3 | **Batterie vere**: 75/27, 10 cm M.14, poi 149/35 e 15 cm M.14 | alta | media | ottimi | media | Il pezzo generico è il bersaglio più comune; il 75/27 dà anche la contraerea italiana più diffusa |
| 4 | **DFW C.V e reparti tedeschi** (con Albatros D.III e D.V) | alta | media | ottimi | media | Riempie novembre 1917 – marzo 1918, il periodo più scoperto |
| 5 | **Phönix D.II / D.IIa** | media | media | buoni | **piccola** | Due reparti già in lista, derivato dal D.I, difetti con data |
| 6 | **R.E.8** | alta | media | ottimi | media | Due squadroni già in lista; la direzione del tiro trova il suo aereo |
| 7 | **SVA 5** | media | alta | **i migliori** | media | Scappare invece di duellare; Vienna |
| 8 | **Ambulanza e ospedale da campo** | alta | alta | buoni | **piccola** | Introduce ciò che non si colpisce |
| 9 | **Ponti militari dell'ottobre 1918** | alta | alta | discreti | piccola–media | Estende la passerella; dà la battaglia finale |
| 10 | **Trincee, reticolati, camminamenti in rilievo** | alta | media | buoni | media | La prima linea oggi è un colore |
| 11 | **Nieuport 27** | media | media | buoni | media | Italiani e francesi con un modello solo |
| 12 | **Bristol F.2b** | media | alta | ottimi | media | Il biposto che attacca |
| 13 | **Lancia 1ZM, motociclette, ciclisti** | media | media | discreti | piccola | Animano ritirata e inseguimento |
| 14 | **Hangar Bessonneau e varietà dei campi; 8 cm M.14 R.** | media | bassa | discreti | piccola | Poco lavoro, si vede a ogni decollo; l'M.14 R. alza il tetto della contraerea |
| 15 | **AEG G.IV** | media | alta | buoni | grande | **Fatto nella 2.10** ([dossier 59](59_aeg_g4.md)). Prima del Gotha: più presente nell'inverno 1917–18 |
| 16 | **Macchi M.5** (fatto nella 2.14) **e W.18** (fatto nella 2.15) | media | **altissima** | buoni | grande | Un mestiere nuovo, ma chiede acqua, base e laguna |
| 17 | **Gotha G.IV (LVG)** | media | alta | buoni | grande | **Fatto nella 2.12** ([dossier 61](61_gotha_g4.md)) |

Rimandati: teleferiche (dopo il rilievo), Decauville (serve un tracciato), 30,5 cm (serve una batteria documentata), treno armato (servono documenti), SP.4.

**Primo gruppo sensato** [S]: 5 e 8, piccoli e subito visibili; poi 1, 2 e 3.

---

## 10. Che cosa non sono riuscito a verificare

- **Ordine di battaglia tedesco completo**: ho le tre Jasta (solo Wikipedia) e citazioni di FA 2 e Kagohl IV. Nessun elenco delle Flieger-Abteilungen con campi e date.
- **Escadrille francesi**: tipi, luoghi e mesi vengono da didascalie di Méchin. Date di partenza non trovate. La serie «Les escadrilles françaises sur le front de Vénétie» è [schedata dalla biblioteca della Difesa francese](https://bibliotheques-numeriques.defense.gouv.fr/impression/document/adbf5233-5950-4fa9-9f84-fb5efc7c8e51): il sito non ha risposto.
- **Numeri al fronte nel 1918** per Pomilio, SVA, R.E.8, DFW, AEG; pezzi italiani calibro per calibro; quadrupedi, ambulanze e trattori italiani.
- **Sul posto**: tracciati Decauville, teleferiche del Grappa, tipi di hangar campo per campo, apparecchi d'ascolto, fonotelemetria, treni armati dietro il Piave, batterie da 30,5.
- **Nieuport 27**: circa 100 o circa 200 comprati. Nella stessa fonte la 81ª e la 78ª li avevano a giugno 1918: da confrontare con `data/reparti/piave.toml` prima di toccarlo.
- **Lancia 1ZM a ottobre 1918**: 88 nuove e squadriglie 3ª–15ª vengono da un estratto; la pagina rimanda altrove. Le altre fonti sono nel [dossier 55](55_lancia_1zm.md).
- **Libri non consultati** e decisivi: Gentilli-Varriale, *I reparti dell'aviazione italiana nella Grande Guerra*; Callegari, *Il fronte del cielo*; Farndale, *The Forgotten Fronts*; Pignato-Cappellano, *Gli autoveicoli da combattimento dell'Esercito Italiano*.
- Le pagine di flyingmachines.ru riportano libri scansiti; alcune erano troppo lunghe e sono state lette solo in parte (DFW, Nieuport, Bristol).
