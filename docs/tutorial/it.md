# Tastiera multilingue per Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · **Italiano** · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Questo programma sostituisce la tastiera su schermo del 3DS. Ha lo stesso aspetto dell'originale, si apre negli stessi punti (giochi, menu HOME, Impostazioni della console, browser) e permette di scrivere in molte più lingue.

![Tastiera multilingue per Nintendo 3DS](../images/keyboard-it.png)

- Coreano, inglese, giapponese, cinese (pinyin, zhuyin, cangjie), russo e lettere accentate delle lingue europee
- Conversione in kanji e in caratteri cinesi, simboli e icone del 3DS
- Un solo download per le console di tutte le regioni, sia vecchi modelli sia New 3DS / 2DS
- Non scrive nulla nella memoria interna della console (NAND). Basta eliminare una cartella per riavere la tastiera originale

## 1. Cosa serve

- Una console con **Luma3DS** (custom firmware). Se non ce l'hai ancora, segui prima [3ds.hacks.guide](https://3ds.hacks.guide/)
- Circa 40 MB liberi sulla scheda SD
- Un modo per copiare file sulla scheda SD (lettore di schede o app FTP)

## 2. Fai un backup

Copia sul PC la cartella `luma` della scheda SD. Se non hai mai fatto un backup della NAND con GodMode9, questo è il momento giusto; conservalo in un posto sicuro.

## 3. Installazione

1. Scarica `multilingual-keyboard-3ds-v1.1.zip` dalla pagina Releases ed estrai i file.
2. Spegni la console e inserisci la scheda SD nel PC.
3. Copia le cartelle `luma` e `3ds` dello zip nella cartella principale (root) della scheda SD. Se ti viene chiesto, unisci le cartelle.
4. Rimetti la scheda SD nella console. **Tieni premuto SELECT** mentre la accendi.
5. Nel menu di Luma3DS attiva **Enable game patching**, poi premi START per salvare.
6. Apri un punto in cui si scrive del testo, per esempio il nome di una cartella del menu HOME. Se appare la nuova tastiera, è tutto a posto.

Lo zip contiene una cartella per ogni regione. La console usa solo quella della propria regione, quindi puoi lasciare le altre.

## 4. Scegli le lingue

1. Apri l'Homebrew Launcher e avvia **Multilingual Keyboard Settings**.
2. Tocca una riga per selezionarla e toccala di nuovo per attivarla o disattivarla. ▲▼ cambia l'ordine, [Iniziale] la mette al primo posto.
3. Tocca **Salva**. La prima volta può richiedere alcuni secondi, perché vengono preparati i caratteri di altri paesi.
4. Tocca **Prova tastiera** per fare una prova. La lingua di questa app si cambia con [Lingua].

![Multilingual Keyboard Settings](../images/settings-it.png)

## 5. Come si usa

- **Tasto globo** o **L / R**: passa alla lingua successiva. Se c'è spazio, sopra i tasti compaiono anche i pulsanti delle singole lingue
- **B** cancella, **Y** inserisce uno spazio, **START** è OK, **SELECT** è Annulla, sinistra e destra spostano il cursore
- Giapponese e cinese: scrivi la pronuncia, poi tocca una parola nella riga sopra i tasti
- Inglese, simboli, icone e caratteri a larghezza piena sono sempre disponibili

## 6. Se hai già installato un'altra tastiera modificata

Esempio: [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). Si installa con FBI e sostituisce la tastiera originale dentro la console. La nostra prende immagini e colori dalla tastiera presente nella console, quindi vedresti i colori e alcune scritte della tastiera modificata. Hai due possibilità.

**La nostra tastiera funziona anche se l'altra è installata.** Sono comunque possibili conflitti: se qualcosa non va, rimuovi la tastiera modificata come spiegato sotto.

> **Non eliminare semplicemente il titolo della tastiera con FBI.** I giochi e il menu HOME potrebbero non aprire più nessuna tastiera. Eliminalo solo se lo chiede la guida di quel progetto, e in quel caso segui la guida fino alla fine.

**Metodo semplice:** lasciala e installa la nostra come spiegato sopra. Funziona tutto, cambia solo l'aspetto.

**Tornare all'aspetto originale:** prima rimuovi la tastiera modificata con la guida del suo progetto. Per Coool Custom Keyboard:

1. Apri la parte [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) nella pagina del progetto e tienila aperta mentre lavori.
2. **Primo metodo, il più semplice:** apri FBI, scegli SD, vai in `gm9/customkyb`, scegli `Keyboard_Original.cia` e installalo. Questo file è stato creato durante l'installazione della tastiera modificata.
3. **Se il file non c'è più**, usa il secondo o il terzo metodo della stessa pagina. Il terzo installa l'originale sopra quella modificata senza eliminare nulla. Il secondo elimina prima la tastiera, quindi subito dopo devi completare l'aggiornamento di sistema in modalità di recupero.
4. Riavvia la console. Dovrebbe apparire la tastiera originale. Se hai già installato la nostra, per controllare disattiva per un momento Enable game patching.
5. Ora installa la nostra tastiera come spiegato sopra.

Questi passaggi vengono dalla pagina di quel progetto e non li abbiamo provati noi. Se la pagina dice qualcosa di diverso, segui la pagina. Usi un'altra tastiera modificata? Cerca nel suo progetto la guida per rimuoverla. Se non c'è, usa il metodo semplice.

## 7. Disattivare o rimuovere

Elimina o rinomina la cartella della tua regione sulla scheda SD. Alla prossima accensione torna la tastiera originale. Le impostazioni sono in `3ds/ukbd`; puoi eliminare anche quella cartella.

| Regione | Cartella |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. Se qualcosa non va

**La tastiera è uguale a prima**  
Controlla che Enable game patching sia attivo e che i file siano direttamente in `luma/titles/` e non in un'altra cartella al suo interno.

**La console si blocca quando si apre la tastiera**  
Tieni premuto il pulsante POWER per spegnerla. Nella cartella della tua regione devono esserci solo `code.bin` e `exheader.bin`. Elimina gli altri file che trovi lì, come `code.ips` o una cartella `romfs` di un'altra patch.

**I caratteri sono illeggibili o appaiono come ?**  
Elimina la cartella `3ds/ukbd/cache` e tocca di nuovo Salva in Multilingual Keyboard Settings. Se nella console manca un carattere necessario, l'app chiede prima conferma e poi installa quello originale dal server di aggiornamento di Nintendo (serve il Wi-Fi). Se il carattere coreano della console è stato sostituito con uno che la tastiera non può usare, l'app propone di ripristinare l'originale (funzione di prova). Solo in questi due casi scrive nella memoria della console, e solo con il tuo consenso.

**Non appaiono kanji o parole cinesi**  
Manca la cartella `3ds/ukbd/dict`. Copiala dallo zip.

**Voglio ricominciare da capo**  
Elimina `3ds/ukbd/config.ini`.

## 9. Console provate

Per le prove sono state usate solo queste console vere:

| Console | Versione del sistema | Luma3DS | Cosa è stato provato |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Nomi delle cartelle nel menu HOME, scheda Phone, scheda dei simboli |
| 3DS vecchio modello (Corea) | 11.16.0-42K | 13.5 | Con una versione di poco precedente della tastiera: nomi delle cartelle, Impostazioni della console, browser Internet, app delle impostazioni |

**Nient'altro è stato provato su una console vera.** Altre regioni, modelli e versioni sono stati provati al massimo in un emulatore o con una simulazione. Fai prima una copia di backup della scheda SD e facci sapere com'è andata aprendo una issue. La riparazione automatica aggiunta nella versione 1.1 è stata provata solo su PC, non su una console.
