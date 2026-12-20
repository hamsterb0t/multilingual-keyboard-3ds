# So funktioniert die mehrsprachige Tastatur

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · **Deutsch** · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Diese Seite erklärt, wie die Tastatur in das System kommt, wie sie aussehen kann wie das Original, ohne es zu enthalten, und wie das Tippen funktioniert. Um die Tastatur zu benutzen, musst du das nicht wissen. Dafür gibt es die [Anleitung](../tutorial/de.md).

## 1. Die Tastatur ist ein eigenes Programm

Auf einem 3DS ist die Bildschirmtastatur kein Teil des Spiels. Sie ist ein kleines eigenes Programm im Systemspeicher (NAND), ein sogenanntes **Library Applet**. Wenn ein Spiel, das HOME-Menü oder die Systemeinstellungen einen Text brauchen, halten sie an, starten dieses Applet und warten auf die Antwort. Deshalb reicht es, **ein einziges** Programm zu ersetzen, und die Tastatur ändert sich überall, wo die Systemtastatur benutzt wird. Spiele, die ihre eigene Tastatur zeichnen, sind nicht betroffen.

Jede Region hat ihren eigenen Tastaturtitel:

| Region | Titel-ID |
|---|---|
| Japan | `000400300000C002` |
| USA | `000400300000C802` |
| Europa, Australien | `000400300000D002` |
| China | `000400300000D802` |
| Korea | `000400300000DE02` |
| Taiwan | `000400300000E402` |

## 2. Wie sie ersetzt wird, ohne den NAND anzurühren

[Luma3DS](https://github.com/LumaTeam/Luma3DS) schaut beim Laden eines Programms in `luma/titles/<Titel-ID>/` nach (Einstellung **Enable game patching**). Zwei Dateien dort ersetzen das Programm im Arbeitsspeicher:

- `code.bin`: unser Programm. Es ist für jede Region dasselbe.
- `exheader.bin`: die Beschreibung, die das Betriebssystem liest, bevor es ein Programm startet: wie groß seine Teile sind, welche Systemdienste es benutzen darf und wie wichtig es im Vergleich zu anderen Programmen ist.

Beide erstellt `tools/make_exheader.py` allein aus unserem eigenen Programm. Der Datenteil der Originaltastatur, ihr **RomFS**, wird nicht ersetzt. Unser Programm läuft also mit den Bildern, Tönen und Texten des Originals neben sich, als wären es seine eigenen.

Fehlt der Ordner auf der SD Card, startet Luma3DS wieder die Originaltastatur.

## 3. Das Gespräch mit dem Spiel

Das Betriebssystem legt fest, wie ein Programm und seine Tastatur miteinander sprechen. Unsere Tastatur muss dasselbe in derselben Reihenfolge sagen wie das Original:

```
Spiel                                  Tastatur
 │  „Ich brauche dich“ + Größe des Bildes │
 │ ─────────────────────────────────────→ │
 │      „hier ist Speicher für dein Bild“ │
 │ ←───────────────────────────────────── │
 │  „Start“ + Regeln + geteilter Speicher │
 │ ─────────────────────────────────────→ │  du tippst
 │     „ist dieser Text in Ordnung?“      │  (nur, wenn das Spiel prüfen will)
 │ ←────────────────────────────────────→ │
 │     Text + gedrückte Schaltfläche      │
 │ ←───────────────────────────────────── │
```

Die Regeln sagen der Tastatur, wie viele Zeichen erlaubt sind, wie die Schaltflächen heißen, welche Zeichen verboten sind, ob der Text leer sein darf und ob es ein Passwort ist. Unsere Tastatur hält sich daran wie das Original.

Hier kommt es auf Kleinigkeiten an. Einige davon zeigten sich erst auf einem echten System:

- Die Systemeinstellungen laden die Tastatur im Voraus und benutzen sie vielleicht nie. Sie muss ohne Zeitlimit warten und sich sofort schließen, wenn sie dazu aufgefordert wird. Sonst bleibt der Bildschirm schwarz.
- Alle Library Applets teilen sich etwa 6 MB Speicher. Ein Spiel kann die Tastatur in dem Moment wieder öffnen, in dem sie sich schließt. Deshalb gibt unsere ihren Speicher zurück, bevor sie dem Spiel meldet, dass sie fertig ist. Reicht es dann immer noch nicht, wartet die nächste bis zu 3 Sekunden.
- Über einem Spiel senkt die Tastatur ihre eigene Priorität. Sonst würde die Musik dahinter knistern.

## 4. Sie sieht aus wie das Original, weil sie dessen Dateien benutzt

Das RomFS der Tastatur enthält Dateien in Nintendos Layout-Formaten: BCLYT (was wo auf einem Bildschirm ist), BCLIM (Bilder), BCLAN (Animationen), MSBT (Texte) und BCWAV (Töne), in Archive gepackt. Unser Programm enthält eigene kleine Leseroutinen für diese Formate, geschrieben nach Beschreibungen der Formate (`lyt.c`, `lfmt.c`, `bcwav.c`). Wenn sich die Tastatur öffnet, macht das Programm Folgendes:

1. Es liest die Tastenlayouts und Bilder aus dem RomFS.
2. Es zeichnet sie mit dem Grafikchip.
3. Es schreibt andere Zeichen auf die Tasten.
4. Es ergänzt, was das Original nicht hat, zum Beispiel die Globus-Taste, die unser Programm selbst zeichnet.

Die sechs Regionen haben fast dieselben Tastenfelder, aber mit anderen Namen für die Teile und mit einigen Tasten an anderen Stellen. Sie werden an die Namen und Stellen der koreanischen Tastatur angepasst, damit der Rest des Programms für jede Region gleich ist.

Deshalb enthält der Download keine Bilder oder Töne von Nintendo, und deshalb zeigt die Tastatur ihre Schaltflächentexte in der Sprache deines Systems.

## 5. Schriftzeichen, die das System nicht hat

Ein System hat eine gemeinsame Schrift im Arbeitsspeicher, mit den Zeichen seiner eigenen Region. Bei einem US-System enthält sie kein Hangul, bei einem koreanischen keine chinesischen Schriftzeichen. Die anderen Schriften liegen ebenfalls im NAND, aber jede ist entpackt etwa 3 MB groß, mehr, als in den Speicher der Tastatur passt. Deshalb:

1. Die Schrift wird einmal Stück für Stück in eine Datei auf der SD Card entpackt (`3ds/ukbd/cache`). **Multilingual Keyboard Settings** macht das beim Speichern, sonst macht es die Tastatur bei der ersten Benutzung. Hat [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) solche Dateien schon erstellt, werden diese benutzt.
2. Nur die Tabellen bleiben im Arbeitsspeicher (etwa 50 KB): welches Zeichen wo liegt und wie breit es ist.
3. Das Bild eines Zeichens wird von der SD Card gelesen, wenn es gebraucht wird, und in einem kleinen Bogen mit den zuletzt benutzten Zeichen aufbewahrt.

Für jedes Zeichen wird zuerst in der gemeinsamen Schrift gesucht, dann in den anderen. Deren Reihenfolge richtet sich nach der Sprache: bei Pinyin zuerst vereinfachtes Chinesisch, bei Zhuyin und Cangjie zuerst traditionelles.

Ein Spiel zeigt deinen Text allerdings nur mit der gemeinsamen Schrift an. Die Tastatur kann Zeichen schreiben, die ein Spiel dann als Kästchen oder Fragezeichen zeigt. Bei Spielen anderer Regionen hilft [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) dabei.

Außerdem hat die koreanische Schrift nur etwa 2.350 häufige Silben, nicht alle 11.172. Tippst du eine Silbe, die ihr fehlt, schreibt die Tastatur den darstellbaren Teil und den Rest als einzelnen Buchstaben, so wie das Original: Aus 닏 wird 니ㄷ.

## 6. Von den Tasten zum Text

Die Eingabe-Engine in `ime/` ist vom Bildschirm getrennt. Sie bekommt eine Taste nach der anderen und verwaltet zweierlei: fertigen Text und Text, der noch zusammengesetzt wird (auf dem Bildschirm unterstrichen). Sie fordert während des Betriebs keinen Speicher an und lässt sich auf einem PC testen.

**Koreanisch, 2-beolsik.** Eine Silbe hat einen Anfangskonsonanten, einen Vokal und vielleicht einen Endkonsonanten. Die Engine merkt sich diese drei und entscheidet bei jeder Taste:

| Taste | Stand | Warum |
|---|---|---|
| ㄱ | ㄱ | Anfangskonsonant |
| ㅏ | 가 | Vokal |
| ㄱ | 각 | vorerst der Endkonsonant |
| ㅏ | 가 + 가 | ein Vokal braucht einen Anfangskonsonanten, also wandert das letzte ㄱ zur nächsten Silbe |

Die Löschtaste geht eine Taste zurück, nicht eine ganze Silbe, solange die Silbe nicht fertig ist.

**Koreanisch, Cheonjiin.** Vokale werden aus drei Strichen (ㅣ ㆍ ㅡ) zusammengesetzt, und Konsonantentasten wechseln bei erneutem Drücken zum nächsten Buchstaben: ㄱ → ㅋ → ㄲ. Die Engine merkt sich die Folge der Striche und Buchstaben und wendet nach jeder Taste noch einmal die 2-beolsik-Regeln darauf an.

**Japanisch.** Romaji werden zuerst zu Kana (`k` + `a` → か). Mit der 50-Laute-Tafel und den Handytasten tippst du Kana direkt. Die Kana sind die **Lesung**, nach der dann im Wörterbuch gesucht wird.

**Chinesisch.** Hier sind Pinyin, Zhuyin oder Cangjie-Codes die Lesung. Bei Pinyin genügen für Wörter mit zwei oder mehr Silben die Anfangsbuchstaben der Silben: Ein zweites Wörterbuch enthält diese Kurzformen.

**Russische** Buchstaben liegen auf ihren üblichen Plätzen. Für **europäische Akzente** gibt es Tottasten (`´`, dann `e` → é).

## 7. Umwandlung ohne Internet

Für Japanisch und Chinesisch zeigt die Tastatur eine Liste von Vorschlägen zur Lesung. Die Reihenfolge ist:

1. Wörter, die zur ganzen Lesung passen, häufige zuerst,
2. bei Japanisch die Lesung selbst in Hiragana und Katakana,
3. Wörter, die nur zum Anfang passen. Wählst du eines davon, bleibt der Rest der Lesung stehen und wird als Nächstes umgewandelt.

Die Wörterbücher sind bis zu 15 MB groß, viel zu viel für den Arbeitsspeicher. Deshalb haben sie ein eigenes Format (`.imd`):

- Die Einträge sind nach Lesung sortiert und in Blöcke von höchstens 4 KB aufgeteilt.
- Ein Index enthält die erste Lesung jedes Blocks. Die Engine halbiert den Index immer wieder, bis ein Block übrig ist, und liest nur diesen Block von der SD Card.
- Benachbarte Einträge einer sortierten Liste beginnen ähnlich. Deshalb gibt jeder Eintrag nur an, wie viele Buchstaben er mit dem vorigen gemeinsam hat, und enthält danach den Rest. Das macht die Datei kleiner.

So braucht eine Suche nur wenige kurze Lesezugriffe und etwa 5 KB Speicher. Woher die Wörter stammen, steht in [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Einstellungen

**Multilingual Keyboard Settings** schreibt die gewählten Sprachen, ihre Reihenfolge und die Startsprache in `3ds/ukbd/config.ini`. Die Tastatur liest diese Datei bei jedem Öffnen, ein Neustart ist also nicht nötig. Zeilen, die sie nicht kennt, behält die App bei. Außerdem schreibt sie die neue Datei vollständig, bevor sie die alte ersetzt.

Was du tippst, bekommt nur das Programm, das danach gefragt hat. Die Tastatur speichert es nicht und verbindet sich nicht mit dem Internet.

## 9. Grenzen

- Ein Programm, das seinen Text selbst prüft, kann trotzdem Zeichen ablehnen, die die Tastatur schreiben kann.
- Ein anderer Mod, der ebenfalls eine `code.bin` in dieselben Ordner legt, lässt sich nicht gleichzeitig benutzen. Bei einem Mod, der als geänderter Tastaturtitel installiert ist, geht das: Unser Programm läuft dann mit den Bildern dieses Mods, deshalb ist nur das Aussehen anders.
- Was auf einem echten System getestet wurde und was nicht, steht in der [README](../../README.md#what-has-been-tested).

## Wo es im Quellcode steht

| Thema | Datei |
|---|---|
| Öffnen, Schließen, Tasten, Bildschirm | `applet/source/main.c` |
| Layouts und Bilder | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| Zeichen aus anderen Schriften | `applet/source/xfont.c` |
| Töne | `applet/source/snd.c`, `applet/source/bcwav.c` |
| Koreanisch | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| Japanisch, Chinesisch | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| Vorschläge und Wörterbücher | `ime/src/reading.c`, `ime/src/dict.c` |
| Dateien für Luma3DS | `tools/make_exheader.py` |
