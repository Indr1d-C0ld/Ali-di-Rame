# 38. Impostazioni, pausa e mod

Scritto il 27/12/2026. Non è una ricerca storica: spiega le scelte, per chi ci rimetterà le mani.

## 1. Schermo

`app/aspetto.hpp`, `piattaforma/finestra.cpp`. La tela resta 960 × 540 a 256 colori. Cambia solo come arriva sulla finestra.

| Modo | Che cosa fa |
|---|---|
| in proporzione (di serie) | la più grande che ci sta, senza deformarla |
| stirata | tutta la finestra |
| a multipli interi | punti quadrati esatti, col bordo che avanza |

«I punti ingranditi, pari»: prima si ingrandisce a un multiplo intero, poi si riduce con una sfumatura. Così i punti sembrano tutti uguali anche a 1366 × 768. Luminosità, contrasto e colore si applicano alla tavolozza, non ai punti: non costano niente.

## 2. Suono

Sette famiglie: motori, vento, armi, scoppi, danni, corpo, carte. L'orecchio simulato continua ad adattarsi al rumore vero. I volumi agiscono dopo. Altrimenti, spento il motore dal menu, si sentirebbero cose che in volo un pilota non sentiva.

## 3. Velocità di gioco

Il volo va a passi fissi di un sessantesimo. La velocità cambia quanti passi si fanno in un secondo di chi gioca, mai quanto è lungo un passo. Una prova vola tre secondi al 100 e al 25 % con gli stessi comandi e pretende lo stesso punto, al bit.

Un duello volato anche solo in parte sotto il 100 % segna il suo tempo a parte («Al rallentatore, in N»). Nel registro la riga comincia con `~`.

## 4. Tastiera

I tasti si salvano per posizione, non per lettera: una tastiera francese ha la barra di gas dove l'ha una italiana. Il nome mostrato è quello del tasto di chi gioca. Dare a un comando un tasto occupato lo toglie all'altro, e il foglio lo dice. I testi d'aiuto si compongono dai tasti veri.

## 5. Pausa

Esc in volo non torna più agli ordini: ferma il gioco. A missione finita torna agli ordini come prima. Si ferma da solo anche quando la finestra perde l'attenzione, se la voce è accesa. In carriera «da capo» c'è solo dove la carriera lo permette.

## 6. Mod

`nucleo/dati.hpp`. Ogni lettore passa da `dati::tabella`, che legge il file di serie e ci sovrappone quelli delle mod accese, dalla prima all'ultima. Le regole sono in [data/MOD.md](../../data/MOD.md).

- Prima di accenderla la mod si prova davvero, con gli stessi lettori del gioco e sopra le altre accese.
- All'avvio si riprova. Se non regge resta fuori, e si apre il foglio sulla riga da correggere.
- Alcuni dati si leggono una volta sola, quindi per cambiare mod il gioco si riavvia da sé.
- Le riprese di prova (`--prova…`) usano sempre i dati di serie.

**Limiti.** Non si aggiungono aerei: il modello disegnato sta nel programma. Il messaggio del lettore TOML resta in inglese, fra parentesi. Carriera e albo sono gli stessi con e senza mod.

## 7. Prove

`test/prove_impostazioni.cpp`, undici. In più `KOTS_TASTI="F10,Tab,@foto.bmp"` guida il gioco vero da una lista di tasti: `!` aspetta, `~` toglie l'attenzione alla finestra, `@` fotografa.

**Non provato**: la vibrazione su un pad vero, la forza dei colpi sulla mano, il nome dei tasti su tastiere non italiane.
