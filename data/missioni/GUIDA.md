# Scrivere una missione

Il modo più comodo è dal gioco: alla scrivania **F7**, poi **N** per una missione nuova o **M** per copiarne una e cambiarla. Il file che ne esce è un testo `.toml` che si apre con qualunque editor: qui c'è tutto quello che ci può stare.

Le vostre missioni stanno nella cartella `missioni/` accanto ai salvataggi (dall'elenco, il tasto **O** la apre). Per darne una a qualcuno basta quel file. Per prenderne una: si trascina sulla finestra del gioco, si importa con **I**, o si copia il testo e si preme **Ctrl+V**. Una mod può portarne quante vuole, in una sua cartella `missioni/`.

## Le regole di tutti

- I punti sono `[latitudine, longitudine, quota]`, in gradi e metri; a terra la quota non serve.
- La prua è in gradi di bussola: 0 nord, 90 est.
- L'ora è quella del sole.
- Voli, cose a terra e scopi si chiamano per nome: due cose non devono avere lo stesso.
- Una parola sbagliata non fa danni: il gioco dice quale voce non va, e perché.

## In cima al file

| Voce | Che cos'è |
|---|---|
| `missione = 1` | ci vuole sempre: è la versione del formato |
| `titolo`, `autore`, `racconto` | quello che si legge nell'elenco e sull'ordine |
| `bene`, `male` | la frase del rapporto, se riesce e se no |
| `data = "1918-06-17"` | dal 10 novembre 1917 al 4 novembre 1918; da qui vengono gli aerei al fronte, il cielo, le ore di luce |
| `ora = 8.50` | le otto e mezza |
| `tempo` | 0 sereno, 1 gelo e foschia, 2 tramontana, 3 pioggia e nubi basse, 4 afa, 5 quello che fece quel giorno |
| `limite` | minuti; 0: nessuno |
| `retrovie` | `true`: anche le batterie, i campi e i treni che la carta mette lì quel giorno |

## `[voi]`

`aereo`, `campo`, `da_terra`, `punto`, `prua`, `carico` (quale fra i carichi dell'aereo, da 0; `-1` niente), `razzi`, `compagni` (0–3). La rotta è una serie di `[[voi.rotta]]`, ognuna con `punto` e `nome`.

L'aereo si indica col nome della sua scheda in `data/aerei/`, senza `.toml`: `hanriot_hd1`, `albatros_d3_oef153`, `saml_s2`…

## `[[volo]]`: chi altro è in aria (fino a 12 gruppi, 24 aerei in tutto)

| Voce | Che cos'è |
|---|---|
| `nome`, `aereo`, `quanti`, `punto`, `prua` | |
| `bravura` | da 0 a 1: reazione, mira, sangue freddo; l'aereo resta lo stesso |
| `fa = "caccia"` | cerca chi sta dall'altra parte |
| `fa = "rotta"` | segue i punti di `rotta`, e si difende |
| `fa = "scorta"` | resta con `di`: il nome di un volo, o `"voi"` |
| `fa = "assalto"` | attacca `di`: il nome di una cosa a terra |
| `rotta = [[lat, lon, quota], …]` | fino a 12 punti |
| `entra` | dopo quanti minuti compare; `-1`: solo quando lo chiama un evento |

## `[[terra]]`: che cosa c'è sotto (fino a 40)

`che`, `nome`, `nostra` (`true`: italiana), `punto`, `prua`, `quanti`. I tipi: `batteria`, `contraerea`, `pallone` (con `cavo`, metri), `nido`, `deposito`, `accampamento`, `parco`, `treno`, `ospedale`, `ponte` (con `altra_riva`), `colonna`, `fanteria`, `blindate` e `ciclisti` (con `arriva`). Con le sole mitragliatrici si distruggono i nidi e i palloni, si fermano le colonne di carri e si disperdono fanteria e ciclisti; per il resto, autoblindo comprese, ci vogliono le bombe. Entro 2,5 km dal fronte di quel giorno una cosa può stare anche dalla parte dell'altro. Il fronte è quello vero: fermo sul Piave fino al 26 ottobre 1918, poi di giorno in giorno più avanti.

`colonna` (carri), `fanteria` (plotoni), `ciclisti` (plotoni di bersaglieri, solo italiani) e `blindate` (autoblindo Lancia, solo italiane) camminano da `punto` ad `arriva`, per le strade della carta quando ce ne sono; `quanti` arriva a 24, a 12 per i ciclisti e a 6 per le autoblindo. I ciclisti vanno tre volte più svelti dei fanti. Partono già in fila, e dopo un'ora di volo saranno tre o quattro chilometri più in là. le teste di ponte c'erano davvero.

Un treno va messo su un binario e un ponte da riva a riva: l'editor lo fa da sé.

## `[[scopo]]`: che cosa si deve fare (fino a 8)

| `che` | Che cosa vuole |
|---|---|
| `abbatti` | `quanti` aerei; `chi`: di quale volo, o nessuno per chiunque |
| `distruggi` | `quanti` pezzi di `chi`, una cosa a terra |
| `proteggi` | `quanti` aerei di `chi` riportati di qua |
| `proteggi`, con `cosa` al posto di `chi` | una cosa vostra a terra che deve restare intera: riesce quando chi la attacca se n'è andato o è caduto, fallisce se la colpiscono |
| `rifornisci` | `quanti` ceste di viveri intere entro `raggio` metri da `punto` |
| `raggiungi` | passare entro `raggio` metri da `punto` |
| `resisti` | restare in volo per `minuti` |
| `torna` | posarsi dalla propria parte |

Le ceste si lasciano con la leva delle bombe, ma solo entro 2,6 km dal punto: altrove la leva resta delle bombe. Un caccia ne porta due, lo SVA sei, un biposto otto, un bombardiere diciotto. Quelle che cadono in acqua o troppo lontano sono perse.

Con `facoltativo = true` si segna sul rapporto ma non decide. `testo` sostituisce la frase scritta dal gioco.

## `[[evento]]`: che cosa succede dopo (fino a 24)

`quando = "tempo"` (dopo `minuti`), `"vicino"` (chi gioca passa entro `raggio` da `punto`), `"scopo"` (raggiunto lo scopo numero `scopo`, il primo è 1), `"perduto"` (non resta nessuno di `volo`). Allora si legge `testo`, ed `entra` fa comparire un volo.

## Consigli

- Mettete chi arriva dopo ad almeno sei chilometri: a tre chilometri lo si vede comparire dal niente.
- Provate con F5 dall'editor: la missione vola com'è, anche se non è ancora salvata, e poi si torna alla carta.
- Gli scopi si leggono in volo sulla carta del ginocchio (J).

## Legare le missioni in una campagna

Due righe facoltative, in cima al file accanto a `bene` e `male`:

| chiave | che cosa dice |
|---|---|
| `poi_bene` | la missione che segue se si riesce |
| `poi_male` | la missione che segue se si fallisce |

Il valore è il nome del file che segue, senza cartella e senza `.toml`: `poi_bene = "solstizio_2_i_ponti"`. Si cerca prima fra le missioni dello stesso posto (le proprie, quelle del gioco, quelle della stessa mod), poi fra le altre. Senza una delle due righe la storia, da quella parte, finisce lì.

Al ritorno l'elenco porta da solo alla missione che segue; nessuna è chiusa a chiave, e si può entrare nella storia dove si vuole. Nell'editor le due voci stanno nel foglio «Missione»: «riuscita, poi» e «fallita, poi». Esportando, ricordatevi di dare tutti i file della campagna, non solo il primo.

Gli esempi sono nel gioco: «Solstizio», quattro file sul giugno 1918, e «Vittorio Veneto», sei file dal 27 ottobre al 4 novembre 1918, tutti e due con due strade in mezzo.
