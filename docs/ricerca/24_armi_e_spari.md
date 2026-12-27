# 24. Le armi viste da chi le usa, e gli spari

Legenda: **[F]** fonte, **[C]** calcolato, **[S]** stima, **[M]** misurato nel simulatore.

## 1. La Vickers da aereo

- Castello rettangolare di lamiera chiodata; a sinistra la cassetta stretta della molla di recupero; a destra la manovella di armamento [F67].
- In cima due coperchi incernierati, col blocco del nastro sotto quello davanti; i bossoli escono dal fondo [F67].
- Il manicotto dell'acqua resta, vuoto e con lunghe feritoie: regge la canna e lascia passare l'aria [F67, F68].
- Nastro di maglie d'acciaio che si separano dopo il colpo.
- Camel: due leve di caricamento grandi, dette Hyland, dalla metà del 1917; anello sopra l'arma di destra [F70].
- Le misure dei particolari (bulloni, spessori, molle) sono una stima [S].

## 2. La Schwarzlose da aereo

- La M.16 pesa molto meno di quella di fanteria: 29 libbre contro 43 [F71].
- Le armi da aereo persero il cono rompifiamma: la canna è corta e la vampa grande [F71]. Quanto grande è una stima [S].
- Le cartucce sono unte da un oliatore: il fumo qui è un terzo più denso [S].

## 3. Che cosa si vede di una raffica

| | Di giorno | Di notte |
|---|---|---|
| Palla ordinaria e perforante | niente | niente |
| Tracciante | un punto chiaro e un filo di fumo che dura meno di un secondo [S] | una striscia di fuoco, visibile da lontano |
| Incendiaria al fosforo | soprattutto il fumo bianco, due secondi e mezzo [S] | una fiamma debole |
| Vampa | un guizzo pallido alla bocca | rischiara arma, montanti e ala |

- Il fumo bianco delle traccianti tedesche è in un racconto di McCudden [F69]. Per le austro-ungariche non c'è una fonte: si comportano allo stesso modo [S].
- Finita la composizione la palla torna invisibile: i tempi sono quelli del dossier 07.
- La striscia notturna è lunga quanto la strada fatta in 34 millesimi di secondo, quella diurna in 8,5: è la persistenza dell'occhio [S].
- La vampa dura un quadro solo. Chi spara di notte resta abbagliato per un attimo: nessuna fonte trovata, è una stima [S].

## 4. Come è fatto nel simulatore

- `grafica/src/arma_pilota.cpp`: le armi fisse sono modelli in tre dimensioni. La manovella batte a ogni colpo, il nastro scorre, le maglie vuote cadono.
- Ogni cartuccia disegnata nel nastro è quella che partirà: punta rossa per la tracciante, nera per la perforante.
- `grafica/src/spari.cpp`: vampa, fumo, bossoli, maglie, scie, traccianti, luce sulle cose vicine, abbaglio.
- Ogni colpo di un aereo lascia uno `Sparo` nella scena (`nucleo/include/nucleo/scena.hpp`): la grafica legge da lì.
- La mano che libera l'arma va sulla manovella vera, dov'è in quel momento.

## 5. Licenze prese

- Sull'Hanriot l'arma è disegnata 37 cm più avanti che nella pianta, sul Camel 46: l'occhio del pilota di progetto le stava addosso [S]. La fisica usa la posizione vera.
- Phönix e UFAG: le armi sono sotto il cofano, e dal posto non si vedono.
- Il lato d'ingresso dei nastri del Camel, da fuori, è una stima [S].

## 6. Fonti

- **F67** Smithsonian National Air and Space Museum, Vickers di fabbricazione Colt, scheda A19690200000: https://airandspace.si.edu
- **F68** Wikipedia in inglese, *Vickers machine gun*: https://en.wikipedia.org/wiki/Vickers_machine_gun
- **F69** Racconti di piloti sul fumo delle traccianti, raccolti nei forum: https://www.greatwarforum.org (discussione 173218), https://combatace.com (39184, 52590)
- **F70** Sulle leve e sui mirini del Camel: https://www.wingsofwar.org
- **F71** Wikipedia in inglese, *Schwarzlose machine gun*: https://en.wikipedia.org/wiki/Schwarzlose_machine_gun ; https://www.forgottenweapons.com
