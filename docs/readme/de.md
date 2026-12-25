[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · **Deutsch** · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# Mehrsprachige Tastatur für Nintendo 3DS

Ersetzt die Bildschirmtastatur des 3DS durch eine, die genauso aussieht, aber viel mehr Sprachen beherrscht: in Spielen, im HOME-Menü, in den Systemeinstellungen und im Browser.

**[Schritt-für-Schritt-Anleitung](../tutorial/de.md)**: Installation und Benutzung, mit Bildern.

| Koreanisch | Japanisch | Chinesisch |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **Russisch** | **Koreanisch, Telefontasten** | **Symbole** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

Aufgenommen auf einem echten koreanischen 3DS beim Benennen eines Ordners im HOME-Menü. Die anderen Bilder auf dieser Seite stammen aus einem Emulator:

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

Einige der Symbolseiten:

| Währungen und Pfeile | Noten, Sterne und Brüche | Ostasiatische Satzzeichen |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **Mathematik** | **3DS-Knöpfe und -Symbole** | **Weitere Knöpfe und Hände** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

Sprachen auswählen in **Multilingual Keyboard Settings**:

![Multilingual Keyboard Settings](../images/settings-de.png) ![Language of the app](../images/settings-languages.png)

## Funktionen

- Koreanisch (2-beolsik, Cheonjiin), Englisch, Japanisch (Romaji, 50-Laute-Tafel, Telefontasten), Chinesisch (Pinyin, Zhuyin, Cangjie), Russisch, Akzentbuchstaben europäischer Sprachen, Symbole und 3DS-Icons
- Umwandlung in Kanji und chinesische Schriftzeichen ohne Internetverbindung
- Ein Download für Systeme aller Regionen, ältere Modelle und New 3DS / 2DS
- Eine Einstellungs-App, **Multilingual Keyboard Settings**, in 12 Sprachen
- In den Systemspeicher (NAND) wird nichts geschrieben. Löschst du einen Ordner auf der SD Card, ist die Originaltastatur wieder da. Fehlt auf dem System eine Schrift, die die App braucht, fragt sie zuerst und installiert dann das Original von Nintendos Update-Server (WLAN nötig). Wurde die koreanische Schrift des Systems durch eine andere ersetzt, die die Tastatur nicht nutzen kann, bietet die App an, das Original wiederherzustellen (Testfunktion). Nur in diesen beiden Fällen schreibt sie in den Systemspeicher, und nur mit deiner Zustimmung.

## Installation in Kürze

1. Du brauchst ein System mit [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Lade die Zip-Datei unter **Releases** herunter und kopiere `luma` und `3ds` ins Hauptverzeichnis der SD Card.
3. Halte beim Einschalten SELECT gedrückt, aktiviere **Enable game patching** und drücke START.
4. Öffne **Multilingual Keyboard Settings** im Homebrew Launcher, wähle deine Sprachen und speichere.

**Benutzt du schon eine andere modifizierte Tastatur,** zum Beispiel [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)? Unsere Tastatur funktioniert auch, wenn diese installiert ist; nur das Aussehen ist anders. Konflikte sind trotzdem möglich. Wenn etwas nicht richtig funktioniert, entferne die andere Tastatur nach [ihrer eigenen Deinstallationsanleitung](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). Lösche den Tastatur-Titel nicht einfach mit FBI. Abschnitt 6 der Anleitung erklärt beide Wege.

## Testumgebung

| System | Systemversion | Luma3DS | Was getestet wurde |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | diese Version: Ordnernamen im HOME-Menü, Registerkarte Phone, Registerkarte Symbole |
| Älterer 3DS (Korea) | 11.16.0-42K | 13.5 | eine etwas ältere Version: Ordnernamen, Systemeinstellungen, Internetbrowser, Multilingual Keyboard Settings |

Die Texte der Einstellungs-App wurden nach diesen Tests überarbeitet. Die neuen Texte wurden nur in einem Emulator geprüft.

**Alles andere wurde nicht auf einem echten System getestet.** Japanische, europäische / australische, chinesische und taiwanische Systeme wurden nur in einem Emulator ausprobiert. Andere Modelle und andere Versionen des Systems oder von Luma3DS wurden nicht ausprobiert.

Wenn du es auf einem anderen System ausprobierst, berichte uns bitte in einem Issue, wie es gelaufen ist.

## Keine Dateien von Nintendo

Die Tastatur liest im Betrieb die Bilder, Töne und Schriftzeichen der Originaltastatur aus deinem eigenen System. Weder dieses Repository noch der Download enthält sie. (Die Screenshots zeigen nur, wie es auf einem System aussieht.) Bitte hänge solche Dateien nicht an Issues an.

## Wie es funktioniert

Wie unser Programm an die Stelle der Originaltastatur tritt, wie es die Bilder in deinem System benutzt und wie aus Tastendrücken in jeder Sprache Text wird.

**[Funktionsweise lesen](../how-it-works/de.md)**

## Für Entwickler

Siehe [docs/BUILD.md](../BUILD.md) (auf Englisch).

| Ordner | Inhalt |
|---|---|
| `applet/` | die Tastatur selbst |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | Eingabe-Engine (reines C99, läuft auch am PC) und Wörterbuch-Skripte |
| `tools/` | erstellt die Dateien für die SD Card |
| `tests/` | Tests, die am PC laufen |

## Lizenz

Der Code steht unter der [MIT License](../../LICENSE). Bibliotheken und Wörterbücher haben ihre eigenen Lizenzen: [THIRD_PARTY.md](../../THIRD_PARTY.md), [ime/DICTIONARIES.md](../../ime/DICTIONARIES.md).

Dies ist ein inoffizielles Fanprojekt. Es wird nicht von Nintendo hergestellt oder unterstützt. Nintendo 3DS ist eine Marke von Nintendo. Benutzung auf eigene Gefahr; mach vorher eine Sicherung.
