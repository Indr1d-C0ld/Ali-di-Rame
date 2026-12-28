# Dossier 23 — La carriera, la pattuglia, gli obiettivi

25 dicembre 2026. Le fonti su gradi, medaglie, formazioni e segnali sono nel [dossier 09](09_assi_gradi_tattiche.md), §4 e §6; reparti e campi nel [dossier 12](12_fronte_vivo.md). Qui si dice che cosa ne ha fatto il gioco e che cosa è stima nostra.

Segni: **[F]** fonte, **[C]** calcolato, **[S]** stima dichiarata.

## 1. Chi gioca è una persona dell'albo

La carriera è una guerra a parte, con un suo diario. Chi gioca ha un foglio matricolare come tutti gli altri, nello stesso albo. Il file è uno solo, si legge a occhio e si aggiunge soltanto: `carriera/1.txt` … `6.txt` nella cartella dei dati. Quello che succede in volo diventa un fatto del fronte; gradi, medaglie, trasferimenti e licenze sono fatti dello stesso genere.

- **Dove ci si presenta**: ai reparti che quel giorno esistevano, su un aereo che il gioco sa far volare. Dalla 2.0 anche ai reparti dell'Altopiano. I reparti tedeschi non hanno carriera: restarono pochi mesi e se ne sa troppo poco.
- **Il campo**: quello vero, se è sulla carta; se no il più vicino della stessa parte, chiamato «campo avanzato» [S].
- **Gli ordini**: il reparto lavora davanti al suo campo. Si provano diversi luoghi e si tiene il primo entro 30 km, o il più vicino.

## 2. Gradi

Le scale sono quelle documentate. Fra truppa e ufficiali c'è un muro: chi viene dalla truppa si ferma a maresciallo (o al grado austro-ungarico corrispondente) [F 09 §4.2, §4.3]. Merito e anzianità necessari sono **[S]**.

| Da | Merito dall'ultimo grado | Giorni | Serve anche |
|---|---|---|---|
| aspirante, Fähnrich | 22 | 25 | |
| sottotenente / Leutnant / 2nd Lieutenant | 65 | 75, 80, 75 | |
| tenente / Oberleutnant / Lieutenant | 150, 160, 150 | 110, 120, 100 | guidare una pattuglia |
| capitano / Hauptmann / Captain | 250, 260, 250 | 140, 150, 140 | comandare un reparto |
| truppa, per gradino | 14, 26, 45, 60 | 15, 28, 50, 70 | |

**Merito di un volo** [S]: 3 se il compito è riuscito, 0,8 se no; 0,6 se si torna; 7 per vittoria riconosciuta, 2 per una chiesta e basta; 5 per un pallone; −3 per l'aereo perduto. Il gregario prende o perde 1,4 secondo quanto è rimasto al suo posto. Chi guida perde 2 punti per ogni compagno non tornato.

## 3. Incarichi

| Incarico | Quando [S] | Che cosa cambia |
|---|---|---|
| gregario | all'inizio | un ordine solo; guida il più alto in grado che ha testa per farlo |
| capocoppia | 6 voli, 22 di merito | un compagno, due ordini fra cui scegliere |
| capopattuglia | 14 voli, 75 di merito e un grado sufficiente | fino a quattro compagni, scelti per nome; formazione; aereo personale |
| comandante | ufficiale, 28 voli, 185 di merito, buona stima | compito e ora li scrive da sé; la proposta si può rifiutare |

Un comandante vero, nominato dalle fonti, non si sostituisce mai: in quel caso il comando offerto è di un altro reparto.

## 4. Medaglie

Nomi e assegni mensili vengono dalle fonti; la croce al merito di guerra nasce il 19 gennaio 1918 [F]. Le soglie sono [S]: nel 1918 decideva un comando, non una tabella. Dalla parte austro-ungarica le medaglie al valore sono della truppa, le croci e la Corona di ferro degli ufficiali [F 09 §4.3].

Il Royal Flying Corps diventa Royal Air Force il 1° aprile 1918, e così sulla scrivania.

## 5. Destino

Si sceglie all'inizio. **Clemente**: chi cadrebbe si sveglia in ospedale (70–130 giorni), chi sarebbe preso ritrova la strada (12–32 giorni) [S]. **Com'era davvero**: il foglio si chiude, e un volo non si può rifare. In tutti e due i casi un volo finito è scritto subito.

## 6. La pattuglia

- **Formazioni**: cuneo, scala a destra e a sinistra, fila, affiancati, rombo. Distanze di 50–80 m e scalino di 20–40 m **[S]**: le fonti lette non danno misure (dossier 09 §6.1).
- **Segnali**: con me, all'attacco, attaccate quello, copritemi, cambiate formazione, a casa. Che i capi facessero segni con le mani e con le ali è documentato; quali, quasi mai **[S]**. Un compagno li vede se guarda, ed entro 850 m: 88–100 % in rotta, 12–50 % nella mischia, secondo la disciplina [S].
- **Chi è indisciplinato** lascia la formazione prima. Con un nemico addosso non c'è ordine che tenga.
- **Urti**: i compagni prevedono quanto passeranno vicini nei cinque secondi seguenti e si scansano sotto i 42 m [S]. Prima di questa regola una scorta finì con due aerei incastrati.

## 7. L'aereo personale

Dipingere un segno proprio era un privilegio di chi contava. Nel gioco servono cinque vittorie o una pattuglia [S]. Emblema, colore, tondo, fascia e muso sono generici e non copiano il segno di nessuno; coccarde, croci e insegne del reparto non si coprono mai.

## 8. Obiettivi

85, in sette gruppi, ciascuno con la sua icona di 40 × 40 punti calcolata dal programma; il cerchio di bronzo, argento o oro dice quanto è difficile. Contano i voli di guerra finiti, dentro e fuori dalla carriera; i duelli hanno i loro. Un volo lasciato a metà non conta. L'elenco sta in `engine/nucleo/src/obiettivi.cpp`, i conti in `obiettivi.txt`.

## 9. Buchi

- Soglie vere di promozione: non trovate.
- Istruzioni di Piccio del 6 giugno 1918 (formazioni, distanze, segnali italiani): non trovate.
- Reparti senza un aereo volabile: chiusi.
