# Come funziona la Tastiera multilingue

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · **Italiano** · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Questa pagina spiega come la tastiera entra nella console, come può avere l'aspetto dell'originale senza contenerla e come funziona la scrittura. Non ti serve per usare la tastiera. Per quello c'è la [guida](../tutorial/it.md).

## 1. La tastiera è un programma a sé

Su un 3DS la tastiera su schermo non fa parte di un gioco. È un piccolo programma separato nella memoria della console (NAND), una cosiddetta **library applet**. Quando un gioco, il menu HOME o le Impostazioni della console hanno bisogno di un testo, si mettono in pausa, avviano questa applet e aspettano la risposta. Per questo basta sostituire **un solo** programma per cambiare la tastiera ovunque si usi quella di sistema. Per i giochi che disegnano una propria tastiera non cambia nulla.

Ogni regione ha il proprio titolo della tastiera:

| Regione | Title ID |
|---|---|
| Giappone | `000400300000C002` |
| USA | `000400300000C802` |
| Europa, Australia | `000400300000D002` |
| Cina | `000400300000D802` |
| Corea | `000400300000DE02` |
| Taiwan | `000400300000E402` |

## 2. Come viene sostituita senza toccare la NAND

[Luma3DS](https://github.com/LumaTeam/Luma3DS) guarda in `luma/titles/<title ID>/` quando carica un programma (impostazione **Enable game patching**). Due file in quella cartella sostituiscono il programma in memoria:

- `code.bin`: il nostro programma. È lo stesso per tutte le regioni.
- `exheader.bin`: la descrizione che il sistema legge prima di avviare un programma: quanto sono grandi le sue parti, quali servizi di sistema può usare e quanto è importante rispetto agli altri programmi.

Entrambi sono creati da `tools/make_exheader.py` a partire soltanto dal nostro programma. La parte dei dati della tastiera originale, la sua **RomFS**, non viene sostituita. Così il nostro programma funziona avendo accanto le immagini, i suoni e i testi dell'originale, come se fossero suoi.

Senza la cartella sulla scheda SD, Luma3DS avvia di nuovo la tastiera originale.

## 3. Il dialogo con il gioco

Il sistema stabilisce come un programma e la sua tastiera comunicano. La nostra tastiera deve dire le stesse cose dell'originale, nello stesso ordine:

```
gioco                                  tastiera
 │  "mi servi" + dimensioni dell'immagine │
 │ ─────────────────────────────────────→ │
 │  "ecco la memoria per la tua immagine" │
 │ ←───────────────────────────────────── │
 │  "inizia" + regole + memoria condivisa │
 │ ─────────────────────────────────────→ │  scrivi
 │    "questo testo va bene?"             │  (solo se il gioco vuole controllare)
 │ ←────────────────────────────────────→ │
 │    testo + quale pulsante si è premuto │
 │ ←───────────────────────────────────── │
```

Le regole dicono alla tastiera quanti caratteri sono consentiti, come si chiamano i pulsanti, quali caratteri sono vietati, se il testo può essere vuoto e se è una password. La nostra tastiera le rispetta come l'originale.

Qui contano i dettagli. Eccone alcuni che sono emersi solo su una console vera:

- Le Impostazioni della console caricano la tastiera in anticipo e magari non la usano mai. Deve aspettare senza limiti di tempo e chiudersi subito quando le viene chiesto, altrimenti la console resta con lo schermo nero.
- Tutte le library applet si dividono circa 6 MB di memoria. Un gioco può riaprire la tastiera nell'istante in cui si chiude, quindi la nostra restituisce la memoria prima di dire al gioco che ha finito. Se è ancora troppo poca, quella successiva aspetta fino a 3 secondi.
- Sopra un gioco la tastiera abbassa la propria priorità. Altrimenti la musica in sottofondo gracchierebbe.

## 4. Ha l'aspetto dell'originale perché ne usa i file

La RomFS della tastiera contiene file nei formati di Nintendo per le schermate, raccolti in archivi: BCLYT (che cosa sta dove su una schermata), BCLIM (immagini), BCLAN (animazioni), MSBT (testi) e BCWAV (suoni). Il nostro programma contiene propri piccoli lettori per questi formati, scritti in base a descrizioni dei formati (`lyt.c`, `lfmt.c`, `bcwav.c`). Quando la tastiera si apre:

1. legge dalla RomFS le disposizioni dei tasti e le immagini,
2. le disegna con il chip grafico,
3. scrive altri caratteri sui tasti,
4. aggiunge ciò che l'originale non ha, come il tasto globo, che è disegnato dal nostro programma.

Le sei regioni hanno tastiere quasi uguali, ma con nomi diversi per le parti e alcuni tasti in altri posti. Vengono ricondotte ai nomi e alle posizioni di quella coreana, così il resto del programma è lo stesso per tutte le regioni.

Per questo il download non contiene immagini o suoni di Nintendo, e per questo la tastiera mostra le scritte dei pulsanti nella lingua della tua console.

## 5. I caratteri che la console non ha

Una console ha in memoria un solo font condiviso, con i caratteri della propria regione. In quello di una console americana non c'è l'hangul, in quello di una coreana non ci sono i caratteri cinesi. Anche gli altri font sono nella NAND, ma ognuno, una volta estratto, occupa circa 3 MB, più dello spazio che ha la tastiera. Perciò:

1. Il font viene estratto una sola volta, un pezzo alla volta, in un file sulla scheda SD (`3ds/ukbd/cache`). Lo fa **Multilingual Keyboard Settings** quando salvi; altrimenti lo fa la tastiera al primo utilizzo. Se [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) ha già creato file di questo tipo, vengono usati quelli.
2. In memoria restano solo le tabelle (circa 50 KB): dove si trova ogni carattere e quanto è largo.
3. L'immagine di un carattere viene letta dalla scheda SD quando serve e tenuta in un piccolo foglio con gli ultimi caratteri usati.

Ogni carattere viene cercato prima nel font condiviso, poi negli altri, in un ordine adatto alla lingua: con il pinyin prima il font del cinese semplificato, con zhuyin e cangjie prima quello del cinese tradizionale.

Un gioco, però, mostra il tuo testo solo con il font condiviso. La tastiera può scrivere caratteri che poi un gioco mostra come quadratino o punto interrogativo. Per i giochi di altre regioni può aiutare [FontSwap](https://github.com/hamsterb0t/fontswap-3ds).

Inoltre il font coreano ha solo circa 2.350 sillabe comuni, non tutte le 11.172. Se scrivi una sillaba che gli manca, la tastiera scrive la parte che si può mostrare e il resto come lettera singola, come fa l'originale: 닏 diventa 니ㄷ.

## 6. Dai tasti al testo

Il motore di scrittura in `ime/` è separato dallo schermo. Riceve un tasto alla volta e gestisce due cose: il testo finito e il testo ancora in composizione (sottolineato sullo schermo). Durante il funzionamento non chiede altra memoria e si può provare su un PC.

**Coreano, 2-beolsik.** Una sillaba ha una consonante iniziale, una vocale e a volte una consonante finale. Il motore ricorda questi tre elementi e decide a ogni tasto:

| Tasto | Stato | Perché |
|---|---|---|
| ㄱ | ㄱ | consonante iniziale |
| ㅏ | 가 | vocale |
| ㄱ | 각 | per ora è la consonante finale |
| ㅏ | 가 + 가 | una vocale ha bisogno di una consonante iniziale, quindi l'ultima ㄱ passa alla sillaba successiva |

Finché la sillaba non è finita, il tasto per cancellare torna indietro di un tasto, non di una sillaba.

**Coreano, Cheonjiin.** Le vocali si compongono con tre tratti (ㅣ ㆍ ㅡ), e i tasti delle consonanti passano da una lettera all'altra quando li premi di nuovo: ㄱ → ㅋ → ㄲ. Il motore conserva la sequenza di tratti e lettere e dopo ogni tasto la rielabora con le regole del 2-beolsik.

**Giapponese.** I romaji diventano prima kana (`k` + `a` → か). Con la tabella dei kana (50 suoni) e con i tasti stile telefono scrivi direttamente i kana. I kana sono la **lettura**, che viene poi cercata nel dizionario.

**Cinese.** I codici pinyin, zhuyin o cangjie sono la lettura. Con il pinyin basta la prima lettera di ogni sillaba per le parole di due o più sillabe: un secondo dizionario contiene queste forme abbreviate.

Le lettere **russe** sono al loro posto abituale. Per gli **accenti europei** ci sono tasti morti (`´` poi `e` → é).

## 7. La conversione senza internet

Per giapponese e cinese la tastiera mostra un elenco di proposte per la lettura. L'ordine è:

1. parole che corrispondono all'intera lettura, prima quelle comuni,
2. per il giapponese, la lettura stessa in hiragana e katakana,
3. parole che corrispondono solo all'inizio della lettura. Se ne scegli una, il resto rimane e viene convertito subito dopo.

I dizionari arrivano a 15 MB, davvero troppi per la memoria. Per questo hanno un formato proprio (`.imd`):

- Le voci sono ordinate per lettura e divise in blocchi di 4 KB al massimo.
- Un indice contiene la prima lettura di ogni blocco. Il motore dimezza l'indice più e più volte finché resta un solo blocco, e legge dalla scheda SD solo quello.
- In un elenco ordinato le voci vicine iniziano allo stesso modo, quindi ogni voce indica solo quante lettere ha in comune con la precedente e poi contiene il resto. Questo riduce le dimensioni del file.

Così una ricerca richiede solo poche letture brevi e circa 5 KB di memoria. Da dove vengono le parole è scritto in [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Impostazioni

**Multilingual Keyboard Settings** scrive in `3ds/ukbd/config.ini` le lingue scelte, il loro ordine e quella iniziale. La tastiera legge questo file ogni volta che si apre, quindi non serve riavviare. L'app conserva le righe che non conosce e scrive per intero il nuovo file prima di sostituire il vecchio.

Ciò che scrivi viene dato solo al programma che l'ha chiesto. La tastiera non lo salva e non si collega a internet.

## 9. Limiti

- Un programma che controlla da sé il proprio testo può comunque rifiutare caratteri che la tastiera sa scrivere.
- Un'altra mod che mette anch'essa un `code.bin` nelle stesse cartelle non si può usare insieme. Una mod installata come titolo della tastiera modificato, invece, sì: il nostro programma funziona allora con le immagini di quella mod, e per questo cambia solo l'aspetto.
- Che cosa è stato provato su una console vera, e che cosa no, è scritto nel [README](../../README.md#what-has-been-tested).

## Dove trovarlo nel codice sorgente

| Argomento | File |
|---|---|
| apertura, chiusura, tasti, schermo | `applet/source/main.c` |
| disposizioni e immagini | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| caratteri di altri font | `applet/source/xfont.c` |
| suoni | `applet/source/snd.c`, `applet/source/bcwav.c` |
| coreano | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| giapponese, cinese | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| proposte e dizionari | `ime/src/reading.c`, `ime/src/dict.c` |
| file per Luma3DS | `tools/make_exheader.py` |
