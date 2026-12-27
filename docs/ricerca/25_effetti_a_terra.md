# 25. Che cosa succede a terra: colpi, schegge, incendi

Legenda: **[F]** fonte, **[C]** calcolato, **[S]** stima, **[M]** misurato nel simulatore.

I ritmi del fuoco sono quasi tutti stime: dell'epoca non abbiamo trovato misure utilizzabili. Sono scelti perché un incendio si possa vedere nascere, e fermarsi da solo, nel tempo di una sortita.

## 1. Dove cade una pallottola

| Superficie | Che cosa si vede |
|---|---|
| terra | uno sbuffo, più alto se è asciutto; con la neve è bianco |
| acqua | uno schizzo sottile |
| pietra, mattone | polvere chiara |
| legno, tela | schegge, o quasi niente |
| ferro | una scintilla |

- A incidenza radente la palla rimbalza, al massimo due volte, e può ancora ferire [S].
- Di una bomba si disegna l'arrivo di circa una scheggia su sette. Le altre colpiscono lo stesso.

## 2. Il fusto di benzina

- Da 175 kg [S]. Bucato, perde; nel fuoco il metallo cede e la benzina calda esce tutta insieme: una palla di fuoco che sale, **poca onda e molto calore** [S].
- Uno su quattro è vuoto e aspetta di tornare indietro [S]. Pieno di vapori, prende prima ed esplode più secco di uno pieno.
- La benzina si sparge in una pozza che si allarga in due o tre secondi. Brucia da 35 a 150 secondi secondo quanta ce n'è [S].
- Due pozze vicine diventano una. Sull'acqua la pozza galleggia, è più larga e dura meno.
- Dove sono: parchi di carri nelle retrovie (dodici fusti) e autocarri cisterna nelle colonne (sei).

## 3. Come passa da una cosa all'altra

Due volte al secondo ogni fuoco scalda quello che ha attorno. Conta:

- **la distanza** dall'orlo della fiamma: oltre 3,5–10 metri, secondo la forza, non arriva niente [S];
- **il vento**, che piega le fiamme: sottovento arrivano fino a due volte e mezza più lontano, sopravvento un terzo [S];
- **che cosa c'è**: fusti, poi tende e reti, hangar, legno, vagoni. Sacchi di terra e ferro non prendono;
- **la pioggia e l'umido**, che più che dimezzano tutto [S].

Tela e legno mandano faville sottovento. Un aereo parcheggiato può prendere fuoco dal vicino. Gli uomini scappano; chi resta nella fiamma si ustiona.

## 4. Case, erba, piante

- Una casa prende fuoco se la colpisce una bomba o una pallottola incendiaria. Stalle e rustici, col fieno, il doppio delle volte.
- Bruciano solai e tetto, non i muri: la fuliggine sale dalle finestre, il tetto si buca, le travi cedono e resta un rudere. Il giorno dopo è ancora lì, nero.
- L'erba brucia solo fra giugno e settembre, se è asciutta. Il fuoco cammina col vento, si ferma su strade, fossi e greti, e lascia il nero.
- Le piante nella pozza diventano tronchi.

## 5. Mezzi e treni

- L'autocarro cisterna: i fusti saltano uno dopo l'altro. Quello con le munizioni segue le regole del dossier 07.
- Il serbatoio di un autocarro comune di rado scoppia: di solito brucia.
- La caldaia di una locomotiva si buca con una perforante veloce. L'ordinaria la ammacca [S].

## 6. Nel codice

`nucleo/src/incendi.cpp` (fuoco che passa), `scena.cpp` (impatti e rimbalzi), `bersagli.cpp` (che cosa prende fuoco), `grafica/src/fumi.cpp` e `campagna.cpp` (come si vede). Prove: `test/prove_incendi.cpp`.
