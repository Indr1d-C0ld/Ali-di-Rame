# 45. Scuole, brevetti, e i gradi di difficoltà

27 dicembre 2026. Per la revisione 1.4. Sigle: [F] fonte, [C] calcolato, [S] stima, [M] misurato nel gioco.

Fonti: HistoryNet, *World War I American Caproni pilots in Italy*, historynet.com/world-war-i-american-caproni-pilots-in-italy; Air & Space Forces Magazine, *Fiorello*, airandspaceforces.com/article/0610fiorello; D. De Roit, tesi, Università di Padova, thesis.unipd.it/handle/20.500.12608/41320, pp. 12-13; dossier [09](09_assi_gradi_tattiche.md).

## 1. Come si imparava

| | | |
|---|---|---|
| Campi scuola | Pisa San Giusto, Coltano, Cameri, Busto Arsizio, Foggia | F |
| Passaggio al caccia | Malpensa, Cascina Costa | F |
| Tiro | San Giusto, Furbara | F |
| Doppio comando, a Foggia | Farman MF.11; voli da 8-10 minuti, poi da 15 | F |
| Primo volo da soli | dopo circa sette settimane | F |
| Primo brevetto | spirali, otto, 45 minuti a 1.200 m; barografo al collo | F |
| Secondo brevetto | manovre, e un viaggio di circa 240 km (Barletta, Bari) | F |
| Da soli sul Caproni | dopo 16 lezioni | F |
| Statunitensi brevettati a Foggia, 28 settembre 1917 - 25 giugno 1918 | 406, di cui 131 sul Caproni | F |

L'istruttore si faceva capire a gesti. La selezione medica scartava molti, in addestramento si moriva spesso, e un soldato poteva insegnare a un ufficiale [F].

**Non trovato**: il testo del regolamento italiano dei brevetti, i voti, i programmi delle scuole di caccia.

## 2. Le dieci lezioni

Rullaggio, decollo, virate, atterraggio, motore spento; stallo e vite, acrobazia, formazione, tiro; brevetto. L'esame prende dal primo brevetto la salita a 1.200 metri, la spirale e l'otto. Voto in trentesimi, ordine e tolleranze sono nostri [S].

- Si fanno con qualunque aereo. L'acrobazia è solo per i caccia; il Caproni salta anche stallo e tiro, e il tiro vuole un'arma fissa davanti.
- In ogni lezione si può chiedere all'istruttore di far vedere. Usa gli stessi comandi di chi gioca, e il volo mostrato non prende voto.
- Provate coll'istruttore ai comandi [M]: tutte e dieci passano con l'Hanriot e con l'Albatros; prove a campione sugli altri aerei, voti fra 20 e 30.

## 3. I gradi

| | Allievo | Pilota | Guerra vera | Senza sconti |
|---|---|---|---|---|
| Bravura dei nemici | 45 % | 75 % | 100 % | 125 % |
| Precisione della contraerea | 35 % | 70 % | 100 % | 125 % |
| Mano dell'istruttore | ali, muso e piede | piede | no | no |
| Segni in aria | nomi e anticipo | nomi | no | no |
| Inceppamenti | no | sì | sì | sì |
| Nastri senza fine | sì | no | no | no |

Tutti [S]. Il grado non tocca aria, motore, legno e pallottole: due voli uguali in due gradi diversi finiscono nello stesso punto (`prove_grado.cpp`).

## 4. Correzioni nate provando

- Il pilota automatico, dopo aver toccato, correva col muso troppo alto: sull'R.E.8 un'ala cadeva e l'aereo si rovesciava. Ora, se l'ala cede, abbassa la coda. Vale per tutti i piloti del gioco.
- L'arma sull'ala di SAML e Pomilio tirava alto: il pilota automatico non toglieva l'inclinazione dell'arma dalla mira.
- L'obiettivo «Tutte quante» si prendeva con otto missioni; ne vengono quattordici.
