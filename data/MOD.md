# Scrivere una mod per Ali di Rame

Una mod è una cartella. Dentro ci sono `mod.toml`, che dice chi è, e gli stessi file che stanno in questa cartella `data/`, anche solo con le righe che cambiano. Nessun programma da installare: basta un editor di testo.

## La prima, in due minuti

1. Nel gioco premete **F10** e andate al foglio **Mod**.
2. Scegliete **crea una mod d'esempio**. Compare nell'elenco: Invio la accende.
3. Scegliete **riavvia il gioco con queste mod**. Lo SPAD VII adesso porta 82 litri di benzina invece di 102.
4. **Apri la cartella delle mod** la mostra sul disco. Copiatela, cambiate nome alla copia, e quella è la vostra.

Nello stesso foglio **una scheda di serie, da guardare e copiare** fa leggere tutti i dati del gioco. Invio ne mette una copia nella cartella `la-mia`, pronta da cambiare.

Le mod stanno nella cartella di chi gioca. Su Linux è `~/.local/share/melchior/ali-di-rame/mod/`.

## Com'è fatta

```
mod/
  accese.txt              quali sono accese, e in che ordine (lo scrive il gioco)
  la-mia/
    mod.toml
    aerei/spad7.toml      solo le righe che cambiano
    enciclopedia/mia.toml una voce nuova del libro
```

`mod.toml`:

```toml
nome = "SPAD più assetato"
autore = "il vostro nome"
versione = "1"
testo = "Che cosa cambia, in due righe. Si legge nel foglio delle mod."
```

## Come si sovrappongono i file

Il gioco legge la scheda di serie e ci mette sopra la vostra. Quello che non scrivete resta com'è.

```toml
# aerei/spad7.toml
[masse]
benzina_l = 82.0
```

- **Numeri, testi, elenchi di numeri**: il vostro prende il posto di quello di serie. Un elenco come `salita = [[2000.0, 400.0]]` si scrive intero.
- **Elenchi di cose** che hanno un `id` o un `nome` (le armi di un aereo, i duelli, i piloti): si confrontano per nome. Se il nome c'è già cambiano solo le righe che scrivete; se non c'è, si aggiunge; con `togli = true` sparisce.
- **Due voci con lo stesso nome** (due mitragliatrici uguali): la prima che scrivete parla alla prima, la seconda alla seconda.
- **Ricominciare da zero**: con `[mod]` e `intero = true` il vostro file sostituisce tutto quello di serie.

```toml
# duelli/duelli.toml: si toglie uno scontro, e a un altro si cambia l'ora
[[duello]]
id = "casa_tagli"
ora = 15.5
```

Se due mod accese cambiano la stessa cosa ha ragione quella **più in basso** nell'elenco. Le frecce di lato la spostano. Un file toccato da più mod è scritto in rosso.

## Che cosa si può cambiare

| Cartella | Che cosa c'è |
|---|---|
| `aerei/` | masse, ali, profilo, motore, serbatoi, armi, bombe, limiti, livrea: una scheda per aereo |
| `mezzi/` | autocarri, cannoni, mitragliatrici, ambulanze |
| `teatro/` | la carta: fiumi, strade, ferrovie, paesi, campi, linea |
| `clima/` | temperature, piogge, venti, giorni documentati |
| `reparti/` | reparti, tipi d'aereo del fronte, piloti veri, nomi per gli altri |
| `duelli/` | gli scontri, chi c'era, da dove cominciano |
| `missioni/` | missioni scritte: un file per ognuna, si aggiungono all'elenco di F7 (come si scrivono: `missioni/GUIDA.md`) |
| `suoni/` | gli spari: file WAV a 16 bit, e `armi.toml` che dice quale arma usa quali |
| `enciclopedia/` | le voci: un file con lo stesso nome la sostituisce, uno nuovo la aggiunge |
| `stile/caratteri/` | i caratteri, in formato FNT2 |

**Suoni.** Un WAV con lo stesso nome di uno di serie lo sostituisce, uno nuovo si aggiunge al suo gruppo: `vicino_mosin_08.wav` diventa la nona ripresa di `vicino_mosin`. Uno o due canali, 16 bit, da 8 a 192 kHz; il volume lo decide il gioco. In `suoni/armi.toml` ogni voce sceglie le riprese, l'intonazione, quanto un colpo è diverso dall'altro:

```toml
# suoni/armi.toml: le Vickers con due registrazioni vostre, vicino_mia_00.wav e vicino_mia_01.wav
[arma.vickers]
vicino = ["vicino_mia"]
intonazione = 1.0
```

I commenti accanto ai numeri dicono da dove vengono: `[F]` fonte, `[C]` calcolo, `[S]` stima. Nell'enciclopedia un numero cambiato da una mod porta il segno **M**.

## Che cosa non si può

- Non si aggiunge un aereo nuovo da pilotare: si cambiano quelli che ci sono. Il modello disegnato di ognuno sta nel programma.
- Una mod contiene solo dati, mai codice.

## Se qualcosa non va

Il gioco prova ogni file prima di accendere la mod: una virgola sbagliata, un numero che manca, un aereo che pesa zero. Nel foglio si legge quale file e quale riga. Una mod che si guasta dopo resta fuori, e il gioco parte lo stesso.

Le mod valgono al riavvio. La carriera e l'albo restano gli stessi file, con o senza mod: se cambiate reparti o piloti conviene cominciare una carriera nuova. Per partire una volta senza mod: `ali-di-rame --senza-mod`.

I profili di joystick e gamepad non sono mod: stanno nella cartella `leve/`, e si fanno, si importano e si esportano dal gioco con F2.
