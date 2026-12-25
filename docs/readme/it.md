[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · **Italiano** · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# Tastiera multilingue per Nintendo 3DS

Sostituisce la tastiera su schermo del 3DS con una che ha lo stesso aspetto ma permette di scrivere in molte più lingue, nei giochi, nel menu HOME, nelle Impostazioni della console e nel browser.

**[Guida passo passo](../tutorial/it.md)**: installazione e uso, con immagini.

| Coreano | Giapponese | Cinese |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **Russo** | **Coreano, tasti del telefono** | **Simboli** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

Schermate di un vero 3DS coreano mentre si dà il nome a una cartella del menu HOME. Le altre immagini di questa pagina vengono da un emulatore:

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

Alcune delle pagine di simboli:

| Valute e frecce | Note musicali, stelle e frazioni | Punteggiatura dell'Asia orientale |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **Matematica** | **Pulsanti e icone del 3DS** | **Altri pulsanti e mani** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

Scelta delle lingue in **Multilingual Keyboard Settings**:

![Multilingual Keyboard Settings](../images/settings-it.png) ![Language of the app](../images/settings-languages.png)

## Cosa fa

- Coreano (2-beolsik, Cheonjiin), inglese, giapponese (romaji, tabella dei 50 suoni, tasti del telefono), cinese (pinyin, zhuyin, cangjie), russo, lettere accentate delle lingue europee, simboli e icone del 3DS
- Conversione in kanji e in caratteri cinesi senza connessione a Internet
- Un solo download per le console di tutte le regioni, sia vecchi modelli sia New 3DS / 2DS
- Un'app delle impostazioni, **Multilingual Keyboard Settings**, in 12 lingue
- Non scrive nulla nella memoria interna della console (NAND). Basta eliminare una cartella sulla scheda SD per riavere la tastiera originale. Se nella console manca un carattere necessario, l'app chiede prima conferma e poi installa quello originale dal server di aggiornamento di Nintendo (serve il Wi-Fi). Se il carattere coreano della console è stato sostituito con uno che la tastiera non può usare, l'app propone di ripristinare l'originale (funzione di prova). Solo in questi due casi scrive nella memoria della console, e solo con il tuo consenso.

## Installazione in breve

1. Serve una console con [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Scarica lo zip da **Releases** e copia `luma` e `3ds` nella cartella principale della scheda SD.
3. Accendi la console tenendo premuto SELECT, attiva **Enable game patching** e premi START.
4. Apri **Multilingual Keyboard Settings** dall'Homebrew Launcher, scegli le lingue e salva.

**Usi già un'altra tastiera modificata,** per esempio [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)? La nostra tastiera funziona anche se quella è installata; cambia solo l'aspetto. I conflitti restano comunque possibili: se qualcosa non funziona bene, rimuovi l'altra tastiera seguendo [le sue istruzioni di disinstallazione](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). Non limitarti a eliminare il titolo della tastiera con FBI. La sezione 6 della guida spiega entrambe le possibilità.

## Console provate

| Console | Versione del sistema | Luma3DS | Cosa è stato provato |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | questa versione: nomi delle cartelle nel menu HOME, scheda Phone, scheda dei simboli |
| 3DS vecchio modello (Corea) | 11.16.0-42K | 13.5 | una versione di poco precedente: nomi delle cartelle, Impostazioni della console, browser Internet, Multilingual Keyboard Settings |

I testi dell'app delle impostazioni sono stati rivisti dopo queste prove. I nuovi testi sono stati controllati solo in un emulatore.

**Nient'altro è stato provato su una console vera.** Le console giapponesi, europee / australiane, cinesi e taiwanesi sono state provate solo in un emulatore. Altri modelli e altre versioni del sistema o di Luma3DS non sono stati provati.

Se fai una prova su un'altra console, facci sapere com'è andata aprendo una issue.

## Nessun file di Nintendo

Mentre è in funzione, la tastiera legge le immagini, i suoni e le lettere della tastiera originale dalla tua console. Né questo repository né il download li contengono. (Le schermate mostrano solo l'aspetto su una console.) Non allegare file di questo tipo alle issue.

## Come funziona

Come il nostro programma prende il posto della tastiera originale, come usa le immagini della tua console e come i tasti diventano testo in ogni lingua.

**[Leggi come funziona](../how-it-works/it.md)**

## Per gli sviluppatori

Vedi [docs/BUILD.md](../BUILD.md) (in inglese).

| Cartella | Contenuto |
|---|---|
| `applet/` | la tastiera vera e propria |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | motore di scrittura (C99 puro, funziona anche su PC) e script dei dizionari |
| `tools/` | crea i file per la scheda SD |
| `tests/` | test da eseguire su PC |

## Licenza

Il codice è sotto [MIT License](../../LICENSE). Librerie e dizionari hanno le proprie licenze: [THIRD_PARTY.md](../../THIRD_PARTY.md), [ime/DICTIONARIES.md](../../ime/DICTIONARIES.md).

Questo è un progetto non ufficiale creato da fan. Non è prodotto né supportato da Nintendo. Nintendo 3DS è un marchio di Nintendo. Usalo a tuo rischio e conserva un backup.
