# 22. Sopwith F.1 Camel

25/12/2026. Undicesimo aereo pilotabile, primo britannico. Apre tre duelli: Jerrard su Mansuè, la fine di Kiss, Barker dal sole ([dossier 21](21_assi_e_duelli.md)).

Segni: [F] fonte, [C] calcolo, [S] stima, [M] misurato sul disegno, sulle fotografie o nel simulatore.

**Fonti**

- **Flight**, 12 settembre 1918, pp. 1019-1020: descrizione da un esemplare catturato, pesi pezzo per pezzo, disegni quotati. [p. 1019](https://brenthugh.com/flightgear/catalog/sopwithCamel-Bombable/Docs/Historical%20Docs/Flight-Sept1918/1918%20-%201019.PDF)
- **Their Flying Machines** (King, Mason, Bruce): https://flyingmachines.ru/Site2/Crafts/Craft25445.htm
- **Wikipedia**: Sopwith Camel, Clerget 9B, Alan Jerrard, William George Barker, József Kiss, Gerald Birks, Gordon Apps, Harold Eycott-Martin, Peter Carpenter, Benno Fiala.
- **J. Arango**, che provò a lungo un Camel in volo; il saggio non è pubblicato, ne abbiamo letto un riassunto: https://forum.il2sturmovik.com/topic/71938-summary-of-essay-by-javier-arango-on-sopwith-camel-handling-characteristics
- Segni: forum theaerodrome.com, discussione 45142 (barre del 66); https://www.largescaleplanes.com/articles/article.php?aid=3147 (B6313, con date che fra loro non tornano).

## 1. Che cosa è documentato [F]

| Parte | Com'era |
|---|---|
| Ali | apertura 8,53 m (8,57 Flight), corda 1,37, scalamento 0,45, 21,46 m²; l'alta tutta diritta, diedro di 5° solo alla bassa; alettoni su tutte e due; apertura rettangolare nel piano centrale, con sponde di compensato |
| Motore | Clerget 9B: 130 CV a 1.250 giri, 134 misurati; 173 kg a secco |
| Peso | 659 kg a pieno carico, 720 con le bombe; 30 galloni di benzina più 7 nel serbatoio a caduta |
| Prestazioni | 188 km/h a terra; 6.500 piedi in 6'00", 10.000 in 10'35", 15.000 in 20'40"; tangenza 5.790 m |
| Armi | due Vickers sincronizzate; cannocchiale fra le due, anello su quella di destra; quattro Cooper da 20 libbre |
| Strumenti | manometro, orologio, altimetro, bussola, due interruttori, contagiri, pulsometro; pompa a mano a destra, leve a sinistra; pompa a vento su una gamba del carrello |
| Tinta | PC10 (ocra gialla con un po' di nero) sopra e sui fianchi, tela chiara sotto |

**Come volava:** il muso cade in virata a destra e sale a sinistra; coda pesante, equilibratore leggerissimo; dallo stallo si va in vite; appena decollati, con la miscela troppo ricca, il motore soffoca. Gli alettoni sono duri e fanno poco, con molta imbardata contraria [Arango].

**In Italia:** 28, 45 e 66 Squadron, 54 caccia in tutto. Il 28 arriva a Milano il 12 novembre 1917. Il 31 ottobre 1918 i 75 Camel F.1 presenti avevano tutti il Clerget.

## 2. Che cosa è una stima [S]

- Fattore di carico (7 g), diametro dell'elica, posto esatto degli strumenti sulla tavola.
- Quanta potenza toglie una miscela sbagliata, e da dove comincia.
- L'efficacia degli alettoni: 0,60 ciascuno, per rollare circa come l'Hanriot.
- Le coordinate di Grossa, S. Pietro in Gu e Mansuè.
- Il 22 giugno 1918 come giorno in cui Birks lascia il fronte: il 21 rivendica ancora una vittoria.
- Un Camel su sette fra i caccia amici che si incontrano, dal 28 novembre 1917.

## 3. I segni

- **28 Squadron**: quadrato bianco sul fianco e sull'ala alta destra, coprimozzi bianchi, una lettera. Il nostro è la «N».
- **66**: due barre bianche, una ritta e una coricata, ai lati della coccarda.
- **45**: una descrizione sicura non c'è, e non è dipinto niente.
- **B6313 di Barker**: muso e deriva neri, fasce, cuore trafitto. Quando Barker è al 28, nel gioco porta solo i segni del reparto [S]; col 139 le strisce bianche erano sette.
- Matricole usate nei duelli: B5648 (Jerrard), B7283 (Eycott-Martin), B6424 e D8101 (Birks).

## 4. Misure nel simulatore [M]

- Salita: 363, 633 e 1.203 s a 1.981, 3.048 e 4.572 m, contro 360, 635 e 1.240. Pareggia a 188 km/h.
- Si rompe a 7,2 g; una richiamata alla velocità massima lo lascia intero.

| | Camel | Hanriot | Aviatik | Albatros | SPAD |
|---|---|---|---|---|---|
| Virata che si regge a 1.000 m, gradi al secondo | 30,3 | 32,5 | 29,5 | 25,5 | 23,8 |
| Secondi per piegarsi di 60° a 130 km/h | 1,55 | 1,50 | 1,70 | 1,80 | 1,93 |

- Con la barra a un terzo, in dodici secondi fa 451 gradi a destra perdendo 81 metri, 390 a sinistra perdendone 3.
- Quaranta duelli alla pari, vinti e persi: contro l'Albatros 15 e 5, l'Aviatik 15 e 8, il Phönix 21 e 2, l'Hanriot 9 e 2, lo SPAD 15 e 3. Rimisurati il 30/12/2026 con la versione 2.8.0: valgono i numeri del [dossier 57](57_nieuport27.md).
- Posa a 79 km/h con 1,1 m/s di caduta. Con mezza ala alta senza tela arriva a 90 e si ferma intero.

## 5. Che cosa si è corretto strada facendo

- **La miscela a terra** partiva tutta ricca e il motore non prendeva: ora si mette in moto un filo più ricchi del giusto.
- **Gli alettoni bassi** erano disegnati come parte di quelli alti: ora si muovono, si bucano e si staccano per conto loro.
- **Il pilota automatico** misurava un'ala rovinata dal solo alettone alto, e il Camel, che ne ha quattro, gli pareva quasi sano: arrivava troppo lento. Ora conta tutti gli alettoni.
- **Il rollio** era di 60° in meno di un secondo: troppo, per le fonti.
- **L'ora dei duelli** è solare: con l'ora legale del 1918 le pagine di Gräser, Kiss e Motta segnavano un'ora di troppo.
- **Il bruno in ombra** si appiattiva: una vernice scura ora rende meno luce, invece di toglierne una quota fissa.

## 6. Che cosa manca

Il segno del 45 Squadron; la tela tolta sopra l'abitacolo e i fori nel cofano del B6313; il Camel notturno e quello da portaerei, che in Italia non c'erano.
