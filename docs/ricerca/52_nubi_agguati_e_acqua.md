# 52 — Nubi diverse, agguati, colpi nell'acqua e nel fango

28/12/2026, per la 2.4. Tre richieste nate guardando il trailer: le nubi sembravano tutte uguali; nubi e sole sono armi, e i piloti devono usarle; un colpo in acqua o nella melma non è un colpo sull'asciutto.
Segni: **[F]** fonte, **[C]** calcolo, **[S]** stima dichiarata.

## 1. Le nubi

**Che cosa c'era.** Il tempo cambia già giorno per giorno e ora per ora ([dossier 08](08_meteo.md)). Le nubi avevano ognuna posto, misura e vita, ma una ricetta sola: sei mucchi in cerchio, un cuore, due cime.

**Adesso** (`nucleo/src/meteo.cpp`, `forma`): cinque specie, più il temporale. Le forme e le misure sono stime [S].

| Specie | Com'è | Raggio | Quando |
|---|---|---|---|
| Straccio | brandelli tirati dal vento, bucati | 80–290 m | bora, bordo dei fronti |
| Cumulo piatto | una focaccia, poche gobbe | 130–460 m | bel tempo, aria stabile |
| Cumulo tondo | un cerchio di mucchi, da una a tre cime | 190–590 m | giornate di cumuli |
| Cumulo torreggiante | due o tre torri, piegate dal vento, fino a poco più di 2 km | 380–860 m | afa, vigilia di temporale |
| Banco | una coperta bassa, lunga nel verso del vento | 520–1300 m | nebbia che si alza, föhn, fronti |

Raggi prima della vita e della copertura del giorno, che li riducono.

- Il carattere del giorno (`slancio`, `stesura`, `stracci`) viene dal tipo di tempo e dal giorno: due giornate di cumuli non danno lo stesso cielo.
- Ogni nube cresce in fretta e si scioglie piano. Sciogliendosi perde i bordi, si buca, la base si sfrangia. Al suo posto ne nasce una diversa.
- **Nubi alte**: fili di cirro a 8200 m o pecorelle a 4300 m. Sono dipinte sul cielo e non nascondono nessuno. Prima della pioggia il cielo alto si vela, come nel dossier 08.
- Stesso giorno e stessa ora: le stesse nubi, per chi le disegna, chi ci si nasconde e chi punta un cannone.
- **Costo.** Quasi tutti i raggi non incontravano nessuna nube. Scartandoli a blocchi di 16 × 12 pixel il disegno scende da 37–53 ms a 20–37 ms nelle scene piene, sullo stesso computer e con altri lavori in corso.

## 2. Sole e nubi come armi

- Il primo dei precetti attribuiti a Boelcke chiede di assicurarsi il vantaggio prima di attaccare e, se si può, di avere il sole alle spalle [F1]. Che ci si avvicinasse coperti da nubi, foschia e sole è ripetuto dalle ricostruzioni [F1], e nel dossier 08 lo dicono Bishop e Bott [F].
- Barker, sul nostro fronte, attaccò dal sole il 21 giugno 1918 ([dossier 21](21_assi_e_duelli.md)).

Nel gioco (`Avversario::apposta`):

1. **Dal sole.** Da lontano chi ha esperienza cerca il punto più comodo della linea fra il bersaglio e il sole, ci va, e scende quando l'altro è abbagliato. Se per arrivarci dovrebbe arrampicarsi troppo, rinuncia: col sole alto di mezzogiorno serve molta quota.
2. **Da dietro una nube.** Sceglie una nube da cui sbucare a poche centinaia di metri dalla rotta dell'altro. Mentre è coperto non lo vede più: si affida a dove pensa che sia, e può sbagliare.
3. **Il rifugio.** Chi è inseguito cerca una nube vera, grande abbastanza e raggiungibile. Vale anche per ricognitori e bombardieri, che passano di nube in nube.
4. **Il novellino va dritto.** Quanto conta l'esperienza è una stima [S].
5. L'osservatore non scatta più quando una nube copre più di un terzo del quadro: aspetta.

Prova (`prove_piloti.cpp`): otto direzioni d'attacco, stesso aereo, uno esperto e uno no. L'esperto arriva dal sole in almeno tre casi più dell'altro.

## 3. Colpi nell'acqua, nelle pozze e nel fango

Il gioco adesso chiede, prima dello scoppio, che cosa c'è in quel punto (`Scena::bagnato`): asciutto, fango, pozza sul fondo di una buca, fiume o laguna, con la profondità. Se gela, il fango è duro.

- **Raffica nell'acqua**: zampilli sottili in fila, inclinati se il colpo arriva di striscio, poi cerchi che si allargano e un poco di schiuma.
- **Granata o bomba nell'acqua**: una colonna di getti alta una dozzina di metri per radice cubica di chilo [S], una corolla bassa, la pioggia che ricade coi suoi cerchi, la schiuma. Se il fondo è vicino la colonna è sporca.
- **Suono**: gli schizzi hanno il loro, da una ripresa vera ([dossier 04](04_suono.md)).
- **Pozza**: acqua torbida e melma; i cerchi si fermano all'orlo.
- **Fango**: getto scuro, più dritto, zolle pesanti e filacce, niente polvere, poco fumo.
- **Asciutto**: come prima, col getto di terra più pieno. La polvere si alza solo qui.
- **Le schegge.** A Passchendaele le granate si seppellivano nel fango, e scoppiavano senza forza o non scoppiavano affatto [F2, F3]. Qui il fango si tiene fino al 38 % delle schegge, fino al 70 % con spoletta a ritardo; l'acqua fonda fino al 60 e al 92 % [S]. Le altre partono più in alto.

## 4. Limiti

- Le granate inesplose nel fango non ci sono.
- La corrente non porta via la schiuma.
- Le nubi alte non fanno ombra e non velano il sole.
- Un pilota guidato dal gioco non perde l'orientamento dentro una nube, chi gioca sì.

## 5. Fonti

- F1. <https://en.wikipedia.org/wiki/Dicta_Boelcke>, letto nell'estratto del motore di ricerca. Le versioni dei precetti sono più d'una.
- F2. <https://www.historyofwar.org/articles/battles_passchendaeleI.html>, dall'estratto
- F3. <https://www.thecanadianencyclopedia.ca/en/article/battle-of-passchendaele>, dall'estratto
