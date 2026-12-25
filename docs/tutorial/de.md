# Mehrsprachige Tastatur für Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · **Deutsch** · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Dieses Programm ersetzt die Bildschirmtastatur des 3DS. Die neue Tastatur sieht aus wie das Original, öffnet sich an denselben Stellen (Spiele, HOME-Menü, Systemeinstellungen, Browser) und beherrscht viel mehr Sprachen.

![Mehrsprachige Tastatur für Nintendo 3DS](../images/keyboard-de.png)

- Koreanisch, Englisch, Japanisch, Chinesisch (Pinyin, Zhuyin, Cangjie), Russisch und Akzentbuchstaben europäischer Sprachen
- Umwandlung in Kanji und chinesische Schriftzeichen, Symbole und die 3DS-Icons
- Ein Download für Systeme aller Regionen, ältere Modelle und New 3DS / 2DS
- In den Systemspeicher (NAND) wird nichts geschrieben. Löschst du einen Ordner, ist die Originaltastatur wieder da

## 1. Was du brauchst

- Ein System mit **Luma3DS** (Custom Firmware). Falls noch nicht vorhanden, folge zuerst [3ds.hacks.guide](https://3ds.hacks.guide/)
- Etwa 40 MB freien Platz auf der SD Card
- Eine Möglichkeit, Dateien auf die SD Card zu kopieren (Kartenleser oder FTP-App)

## 2. Sicherung anlegen

Kopiere den Ordner `luma` deiner SD Card auf den PC. Falls du noch nie eine NAND-Sicherung mit GodMode9 gemacht hast, ist jetzt ein guter Zeitpunkt dafür; bewahre sie an einem sicheren Ort auf.

## 3. Installieren

1. Lade `multilingual-keyboard-3ds-v1.1.zip` von der Releases-Seite herunter und entpacke es.
2. Schalte das System aus und stecke die SD Card in den PC.
3. Kopiere die Ordner `luma` und `3ds` aus der Zip-Datei in das Hauptverzeichnis der SD Card. Wenn du gefragt wirst, führe die Ordner zusammen.
4. Setze die SD Card wieder ein. **Halte SELECT gedrückt**, während du das System einschaltest.
5. Aktiviere im Luma3DS-Menü **Enable game patching** und drücke START zum Speichern.
6. Öffne eine beliebige Texteingabe, zum Beispiel den Namen eines Ordners im HOME-Menü. Jetzt erscheint die neue Tastatur.

Die Zip-Datei enthält einen Ordner für jede Region. Das System benutzt nur den Ordner seiner eigenen Region; die anderen kannst du liegen lassen.

## 4. Sprachen auswählen

1. Öffne den Homebrew Launcher und starte **Multilingual Keyboard Settings**.
2. Tippe auf eine Zeile, um sie auszuwählen, und noch einmal, um sie ein- oder auszuschalten. ▲▼ ändert die Reihenfolge, [Standard] setzt sie an die erste Stelle.
3. Tippe auf **Speichern**. Beim ersten Mal kann das einige Sekunden dauern, weil Schriftzeichen anderer Länder vorbereitet werden.
4. Tippe zum Testen auf **Ausprobieren**. Die Sprache dieser App lässt sich mit [Sprache] ändern.

![Multilingual Keyboard Settings](../images/settings-de.png)

## 5. Benutzung

- **Globus-Taste** oder **L / R**: nächste Sprache. Wenn genug Platz ist, erscheinen über den Tasten auch Schaltflächen für jede Sprache
- **B** löscht, **Y** ist die Leertaste, **START** ist OK, **SELECT** ist Abbrechen, links und rechts bewegen den Cursor
- Japanisch und Chinesisch: Aussprache eingeben, dann ein Wort in der Zeile über den Tasten antippen
- Englisch, Symbole, Icons und Zeichen in voller Breite sind immer verfügbar

## 6. Wenn du schon eine andere modifizierte Tastatur installiert hast

Beispiel: [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). Diese Tastatur wird mit FBI installiert und ersetzt die Originaltastatur im System. Unsere Tastatur übernimmt Bilder und Farben von der Tastatur im System. Du würdest also die Farben und einige Beschriftungen der modifizierten Tastatur sehen. Es gibt zwei Wege.

**Unsere Tastatur funktioniert auch, wenn die andere installiert ist.** Konflikte sind trotzdem möglich. Wenn etwas nicht richtig funktioniert, entferne die modifizierte Tastatur wie unten beschrieben.

> **Lösche den Titel der Tastatur nicht einfach mit FBI.** Spiele und das HOME-Menü könnten dann gar keine Tastatur mehr öffnen. Lösche ihn nur, wenn die Anleitung dieses Projekts es verlangt, und folge ihr dann bis zum Ende.

**Einfacher Weg:** Lass sie, wie sie ist, und installiere unsere wie oben beschrieben. Alles funktioniert, nur das Aussehen ist etwas anders.

**Zurück zum Originalaussehen:** Entferne zuerst die modifizierte Tastatur nach der Anleitung ihres eigenen Projekts. Bei Coool Custom Keyboard geht das so:

1. Öffne auf der Projektseite den Abschnitt [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) und lass ihn beim Arbeiten offen.
2. **Erste Methode, am einfachsten:** Öffne FBI, wähle SD, gehe zu `gm9/customkyb`, wähle `Keyboard_Original.cia` und installiere die Datei. Diese Datei wurde beim Installieren der modifizierten Tastatur erstellt.
3. **Wenn diese Datei fehlt**, nimm die zweite oder dritte Methode auf derselben Seite. Die dritte installiert das Original darüber, ohne etwas zu löschen. Die zweite löscht zuerst die Tastatur; danach musst du sofort das Systemupdate im Wiederherstellungsmodus abschließen.
4. Starte das System neu. Jetzt sollte die Originaltastatur erscheinen. Wenn du unsere schon installiert hast, schalte zur Kontrolle Enable game patching kurz aus.
5. Installiere jetzt unsere Tastatur wie oben beschrieben.

Diese Schritte stammen von der Seite jenes Projekts; wir haben sie nicht selbst ausprobiert. Wenn dort etwas anderes steht, folge der Seite. Du benutzt eine andere modifizierte Tastatur? Suche bei ihrem Projekt nach einer Anleitung zum Entfernen. Wenn es keine gibt, nimm den einfachen Weg.

## 7. Ausschalten oder entfernen

Lösche den Ordner deiner Region auf der SD Card oder benenne ihn um. Beim nächsten Einschalten ist die Originaltastatur wieder da. Deine Einstellungen liegen in `3ds/ukbd`; auch diesen Ordner kannst du löschen.

| Region | Ordner |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. Wenn etwas nicht klappt

**Die Tastatur sieht aus wie vorher**  
Prüfe, ob Enable game patching eingeschaltet ist und ob die Dateien direkt in `luma/titles/` liegen und nicht in einem zusätzlichen Unterordner.

**Das System hängt sich auf, wenn sich die Tastatur öffnet**  
Halte den POWER-Knopf gedrückt, um es auszuschalten. Im Ordner deiner Region dürfen nur `code.bin` und `exheader.bin` liegen. Lösche andere Dateien dort, etwa `code.ips` oder einen Ordner `romfs` eines anderen Patches.

**Zeichen werden falsch angezeigt oder erscheinen als ?**  
Lösche den Ordner `3ds/ukbd/cache` und tippe in Multilingual Keyboard Settings noch einmal auf Speichern. Fehlt auf dem System eine Schrift, die die App braucht, fragt sie zuerst und installiert dann das Original von Nintendos Update-Server (WLAN nötig). Wurde die koreanische Schrift des Systems durch eine andere ersetzt, die die Tastatur nicht nutzen kann, bietet die App an, das Original wiederherzustellen (Testfunktion). Nur in diesen beiden Fällen schreibt sie in den Systemspeicher, und nur mit deiner Zustimmung.

**Es erscheinen keine Kanji oder chinesischen Wörter**  
Der Ordner `3ds/ukbd/dict` fehlt. Kopiere ihn aus der Zip-Datei.

**Ich möchte von vorn anfangen**  
Lösche `3ds/ukbd/config.ini`.

## 9. Getestete Systeme

Getestet wurde nur auf diesen echten Systemen:

| System | Systemversion | Luma3DS | Was getestet wurde |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Ordnernamen im HOME-Menü, Registerkarte Phone, Registerkarte Symbole |
| Älterer 3DS (Korea) | 11.16.0-42K | 13.5 | Mit einer etwas älteren Version der Tastatur: Ordnernamen, Systemeinstellungen, Internetbrowser, die Einstellungs-App |

**Alles andere wurde nicht auf einem echten System getestet.** Andere Regionen, Modelle und Versionen wurden höchstens im Emulator oder in einer Simulation ausprobiert. Sichere zuerst die SD Card und berichte uns in einem Issue, wie es gelaufen ist. Die automatische Reparatur aus Version 1.1 wurde nur am PC getestet, nicht auf einem System.
