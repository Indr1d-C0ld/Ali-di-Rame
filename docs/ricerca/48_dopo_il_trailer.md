# Dopo il trailer: passo, spari, crateri, piloti che ragionano, segnali, inglese

28 dicembre 2026. Sei richieste nate guardando il trailer. Per ognuna: come siamo messi nel codice, che cosa dicono le fonti, che cosa fare.

Segni: **[F]** fonte letta, **[C]** calcolato, **[S]** stima o proposta nostra, **[M]** misurato nel gioco.

## 1. Il passo sulle punte

**Causa trovata [M].** È un segno sbagliato nel disegno dello scarpone (`grafica/src/figura_uomo.cpp`, «scarpone»). La correzione che doveva rimettere la suola in piano veniva sommata al contrario: ogni piede usciva inclinato di circa 35° in giù **[C]**, anche da fermo. Riguarda tutti gli uomini disegnati da vicino.

**Fatto nella 2.1.0**: la correzione qui sotto, e un passo solo per tutti gli uomini (`rulla`, in `nucleo/src/uomo.cpp`): tallone, pianta, punta, marcia e corsa, col bacino che scende quanto chiedono le gambe. Di quel che segue mancano ancora i passi diversi per fango e salita.

La correzione:

```
- const V3 z = unita(Q - C + unita(C - G) * (0.10 * k * 0.62))
+ const V3 z = unita(Q - C - unita(C - G) * (0.085 * k * 0.62))
```

Con questa riga le suole poggiano. Restavano da rifare, nel passo (`figura_campo.cpp`, `fante_da_vicino`):

- lo stacco: fra appoggio e volo la caviglia scende di colpo da 18 a 8,5 cm, e la punta finisce 6 cm sotto terra **[C]**;
- il passo intero: tallone, pianta, punta; il bacino che scende e sale; le spalle contro il bacino;
- passi diversi: marcia, strada, corsa, carico, fango, salita, ferito; ognuno col suo tempo;
- ricontrollare piloti ai pedali, autieri, serventi, uomini in ginocchio e a terra, e le figure lontane (`fante`), che hanno gambe più semplici.

## 2. Gli spari

**Fatto nella 2.1.0**: com'è andata a finire sta in fondo al [dossier del suono](04_suono.md).

**Nella 2.0.0** ogni colpo è calcolato: un'onda, un soffio di rumore, due risonanze, una coda corta (`suono/src/ricette.cpp`). La propagazione è buona e va tenuta: ritardo con la distanza, aria che spegne gli acuti, schiocco della palla prima dello sparo. Il timbro è povero, e i colpi di una raffica si somigliano troppo.

**Proposta [S]**: registrazioni vere per il timbro, la nostra fisica per tutto il resto. Più riprese per arma, mai due uguali di fila; livello, ritardo, filtro ed eco li decide `Ascolto`, come adesso.

| Situazione | Che cosa si deve sentire |
|---|---|
| La nostra arma | colpo secco e vicino, congegno, nastro, bossoli, cellula che trema |
| Un'altra arma, vicina o lontana | schiocco della palla, poi il rapporto; da lontano solo il tamburellare sordo |
| Colpiscono noi | tela bucata, legno scheggiato, metallo, serbatoio, vetro, cavo che salta; più forte se vicino al sedile |
| Colpiamo un altro | poco o niente per il rumore del motore: si vede più che sentirsi. Colpo ovattato solo a distanza minima, regolabile nelle impostazioni |
| Contraerea e artiglieria | botta, coda lunga, eco dei monti sull'Altopiano |

**Registrazioni trovate** (solo cercate, niente è stato scaricato):

| Raccolta | Licenza | Contenuto | Peso |
|---|---|---|---|
| Free Firearm Sound Library, Still North Media ([archive.org](https://archive.org/details/the-free-firearm-sound-effects-library-by-still-north-media), [OpenGameArt](https://opengameart.org/content/the-free-firearm-sound-library)) | CC0 1.0 **[F]** | armi vere dal vivo; più microfoni; elenco completo delle armi da leggere nel foglio allegato | 228 MB pronta, 3,3 GB grezza |
| [22 caliber gunfire with ricochet](https://freesound.org/people/C-V/sounds/523404/) | CC0 **[F]** | colpi e rimbalzi nel deserto | 0,9 MB, chiede un accesso |
| [Bullet/Gun SFX](https://signaturesounds.org/store/p/bullet-gun-sound-effects-cc0-free-download-wav-sample-pack-) | «CC0» dichiarato dalla pagina | otturatori, bossoli, scatti; nessuno sparo | non detto |
| [Snake's Second Pack](https://f8studios.itch.io/snakes-second-authentic-gun-sounds-pack) | dominio pubblico secondo i commenti dell'autore | .308 e altri, con e senza riverbero | 12 MB |

Non trovato: una Vickers, una Schwarzlose o una Fiat registrate con licenza libera. Si useranno colpi singoli di fucili di potenza simile, montati alla cadenza vera di ciascuna arma: **verosimile, non autentico**, e il gioco lo dirà. Non trovati nemmeno impatti su tela tesa: si faranno mescolando materiali registrati e calcolo.

Se entrano registrazioni vanno corretti README, manuale e Scenario 12, dove diciamo che il suono è tutto calcolato.

## 3. Crateri e danni a terra

**Fatto nella 2.2**: com'è andata a finire sta nel [dossier 49](49_crateri.md).

**C'è già**: ogni bomba lascia una buca con raggio legato alla radice cubica della carica; bruciature, macerie, alberi mozzati, case rotte, ponti; tutto si conserva da un volo all'altro.

**Manca [M]**:

- la forma: ogni cratere è una macchia dipinta in piano, tonda, uguale alle altre a parte il bordo;
- le granate che cadono nella battaglia calcolata lasciano al più quattordici buche per bersaglio, sparse a caso, senza il disegno del tiro;
- le strade colpite non rallentano le colonne.

**Da fare [S]**: conca e orlo in rilievo da vicino; generazione da seme con calibro, spoletta, terreno (ghiaia, argilla, prato, roccia, bosco), angolo di caduta; raggiera di zolle, acqua sul fondo dopo la pioggia, buche che si sovrappongono; ellisse di dispersione allungata lungo il tiro; strisce di bombe secondo rotta e intervallo; strade interrotte e riparate dal genio; muri bucati prima del crollo. Vincolo: contare le buche in vista e semplificarle da lontano.

## 4. I piloti: come ragionano oggi

**C'è già** (`avversario.cpp`, `sortita.cpp`, `albo.hpp`): stessa fisica e stessi comandi di chi gioca; ritardo e campo visivo; sette tratti di carattere; tre maniere documentate; paura, ferite, benzina; passata e risalita per gli aerei pesanti; attacco da sotto ai biposto; rinuncia se non conviene.

**Manca [M]**:

- **Acrobazia**: si vira, si picchia, si risale, si esce dalla vite. Nessuno fa di proposito mezzo giro e rovesciata, Immelmann, looping, tonneau, scivolata, vite finta, forbice.
- **Scelta**: è una catena di condizioni, sempre nello stesso ordine. Il pilota non confronta più mosse possibili.
- **Squadra**: ognuno combatte il suo duello. Nessuno resta in quota a coprire, nessuno libera la coda di un compagno per scelta, non ci sono esche né raccolte.
- **Segnali**: sono frasi scritte sullo schermo. Le ali non dondolano davvero e nessuno alza un braccio.

## 5. La fonte che mancava: l'istruzione di Piccio

Il [dossier 09](09_assi_gradi_tattiche.md) dava per irreperibili distanze, posto del vice e regole di formazione. Il testo c'è: «Istruzione provvisoria» sull'impiego delle squadriglie da caccia, firmata da Pier Ruggero Piccio, ispettore, il **6 giugno 1918**, trascritta su [Il Fronte del Cielo](http://www.ilfrontedelcielo.it/files_5/59_caccia.htm) **[F]**. È una trascrizione: le figure non ci sono e l'originale non l'abbiamo visto.

| Argomento | Che cosa prescrive **[F]** |
|---|---|
| Mai soli | sempre in pattuglia, da tre a cinque aerei, a triangolo, col capo in testa; gli altri indietro e più in alto |
| Due pattuglie | una sopra l'altra, la superiore 100–200 metri più in alto, un po' indietro e di fianco |
| Riconoscere il capo | nastri lunghi al timone o ai montanti; il capo conosce i distintivi dei suoi |
| Vice | stabilito prima, per ogni pattuglia |
| Partenza | subito uno dietro l'altro, il capo per primo; a 100 metri rallenta finché tutti sono a posto, poi sale senza usare tutto il motore |
| Crociera | puntate di 10–15 km oltre le linee |
| Attacco | decide solo il capo; di norma se la posizione è favorevole; prima riunisce chi è rimasto indietro |
| Bersaglio | quello più staccato dagli altri |
| Copertura | prima del volo si dice chi resta in quota durante lo scontro |
| Dopo | formazione tenuta per quanto si può, e ripresa subito |
| Scorta | pattuglia bassa circa 50 metri sopra e dietro i protetti; non farsi portare lontano |
| Bombardieri | circondati; una parte resta sull'obiettivo finché si sono riordinati |
| Mitragliamento | fuoco da 500 fino a circa 200 metri; un'altra pattuglia sopra |
| Giovani attaccati | non fuggire in picchiata diritta, né in scivolata o in vite: la quota è il primo vantaggio |
| Contro i biposto | all'ultimo dietro e sotto il timone, nell'angolo morto, e da vicinissimo |
| Contro i caccia | da dietro, senza perdere la quota |

Conseguenze: i 20–40 metri di scalino e i 100–150 della seconda sezione, che erano una nostra stima, si confrontano con questi numeri. La regola sulla vite spiega una differenza bella da vedere: il giovane disciplinato non la usa, altri sì.

## 6. I segnali fra aerei

Passi letti nel testo originale, cercandoli parola per parola.

| Segnale | Significato | Fonte |
|---|---|---|
| Ali dondolate da chi segue, passando davanti al capo | «c'è un pericolo che non hai visto» | Rickenbacker, cap. 6 **[F]** |
| Ali dondolate dal capo | nemici, attenti e guardate me; oppure all'attacco | Rickenbacker, cap. 9 e 23 **[F]** |
| Ali abbassate più volte | richiamo a chi esce di formazione | Rickenbacker, cap. 5 **[F]** |
| Il capo dei Fokker abbassa un'ala, poi il muso | i sei attaccano insieme | Rickenbacker, cap. 25 **[F]** |
| Razzo rosso Very | si va, a formazione riunita | Rickenbacker, cap. 22 **[F]** |
| Razzo rosso al ritrovo | segnale convenuto al comandante che arriva | Bishop, *Winged Warfare* **[F]** |
| Razzo del capo | attacco | Bott, *Cavalry of the Clouds* **[F]** |
| Razzo di un tedesco, poi giù quasi a picco | esca verso la contraerea, già regolata su quella quota | Bott **[F]** |
| Razzo Very | devo rientrare subito | Bott **[F]** |
| Mano agitata | saluto, congedo, «ti ho riconosciuto»; fra i fratelli Richthofen basta per attaccare affiancati | Bott; Bishop; Richthofen **[F]** |
| Nastri sull'aereo | qui c'è il capo | Piccio; Bishop; «Theta», *War Flying* **[F]** |
| Scoppi della contraerea | batterie tedesche che indicano ai propri aerei dove sono gli altri | Rickenbacker, cap. 6 e 8 **[F]** |
| Indici in croce | «hanno la croce?» | Cavara **[F]** |
| Mani agitate come ali; dita alzate | arriva un aereo; quanti sono | Cavara **[F]** |
| Pollice rovesciato verso il motore | il motore non va | Cavara **[F]** |
| Mano al petto | «sono nostri» | Cavara **[F]** |
| Lampada di bordo, di notte | riconoscimento, con segnali convenuti | Cavara **[F]** |

**Limiti.** Rickenbacker, Bishop, Bott, Theta e Richthofen parlano del fronte occidentale; Cavara di idrovolanti dell'Adriatico, fra pilota e osservatore. Per la caccia italiana è documentato il nastro; ali e razzi sono un'estensione ragionevole **[S]**. Per gli austro-ungarici non abbiamo trovato niente **[S]**. I colori dei razzi cambiavano da reparto a reparto: nel gioco si convengono prima del volo.

Fonti: [Rickenbacker](https://www.wtj.com/archives/rickenbacker/rick06.htm), [Bishop](https://www.gutenberg.org/ebooks/75637), [Bott](https://www.gutenberg.org/ebooks/31211), [«Theta»](https://www.gutenberg.org/ebooks/60808), [Richthofen](https://www.gutenberg.org/ebooks/41159), [Cavara](https://www.gutenberg.org/ebooks/57977).

## 7. Che cosa costruire per i piloti [S]

1. **Repertorio di manovre.** Ogni figura è una sequenza di comandi veri sulla fisica vera, con quota, velocità e abilità richieste. Chi non è capace la sbaglia: perde quota, si avvita, rompe l'aereo. Dipende anche dalla macchina: lo SPAD picchia, l'Hanriot e il Camel girano, il Phönix regge ma è lento a rispondere.
2. **Scelta a punti.** Ogni mezzo secondo circa si confrontano le mosse possibili: energia, posizione, sole, nubi, armi, benzina, ferite, compagni, distanza da casa. Il carattere sposta i pesi; l'esperienza decide quante mosse si conoscono e quanto in fretta si giudica.
3. **Pattuglia che pensa.** Ruoli: attacco, copertura in quota, vice, esca, raccolta. Decide il capo, i segnali arrivano solo a chi li vede. Se il capo cade, passa al vice.
4. **Gesti veri.** Ali che dondolano nella fisica; braccio alzato, dito che indica, pugno, saluto sul modello del pilota; razzi e nastri. Li fanno i compagni e anche chi gioca, col proprio braccio visibile. Il testo sullo schermo diventa un aiuto da spegnere.
5. **Memoria**: chi è stato salvato, chi ha gridato al lupo, chi ha perso l'amico; cambia coraggio e disciplina.
6. **Misure**: tornei automatici fra novizi e assi, con conteggio di manovre, incidenti e aiuti dati, per non fare piloti infallibili.

**A terra**: fanteria che spara, si ripara nelle buche, avanza a sbalzi e si arrende; mitragliatrici che incrociano il tiro; batterie che tacciono quando arriva un ricognitore; contraerea che divide i settori e usa gli scoppi per avvisare i propri caccia; colonne che lasciano la strada e la riprendono. Per queste condotte servono altre letture: qui sono proposte.

## 8. L'inglese

Oggi non c'è un sistema di lingue: i testi stanno nel codice e nei file di dati. Contati alla buona, le stringhe con parole nel codice sono circa 8.700 e le righe di testo nei dati circa 4.200 **[M]**: molte non sono da tradurre, ma il lavoro è ben più grande delle 138 voci dell'enciclopedia. Serve prima la struttura (chiavi, plurali, frasi composte, scelta della lingua al primo avvio e nelle impostazioni, lingue aggiungibili come mod), poi la traduzione. Ogni testo nuovo delle versioni prima andrebbe già scritto con la struttura pronta.

## 9. Ordine proposto

| Tappa | Contenuto | Perché lì |
|---|---|---|
| 2.1 | passo degli uomini, spari registrati, impatti | si nota subito, non tocca le regole |
| 2.2 | crateri e danni procedurali | serve alla fanteria, che nelle buche si ripara |
| 2.3 | manovre, scelta, pattuglia, gesti | il pezzo più grande: una tappa tutta sua |
| 2.4 | condotta di fanteria, batterie, contraerea | usa crateri e segnali già pronti |
| 3.0 | inglese completo e scelta della lingua | dopo, come chiesto; la struttura si può preparare prima |

## 10. Che cosa manca

- L'originale dell'istruzione di Piccio con le figure.
- Istruzioni austro-ungariche per la caccia.
- Il manuale statunitense di caccia del 1918 (Maurer, vol. IV): il sito rifiuta la lettura automatica.
- Condotta della fanteria e della contraerea sotto attacco aereo.
