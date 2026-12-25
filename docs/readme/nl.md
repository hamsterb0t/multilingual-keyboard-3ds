[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · **Nederlands** · [Русский](ru.md)

# Meertalig toetsenbord voor Nintendo 3DS

Vervangt het schermtoetsenbord van de 3DS door een toetsenbord dat er hetzelfde uitziet maar in veel meer talen kan typen: in spellen, het HOME-menu, de Systeeminstellingen en de internetbrowser.

**[Stap-voor-staphandleiding](../tutorial/nl.md)**: installatie en gebruik, met afbeeldingen.

| Koreaans | Japans | Chinees |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **Russisch** | **Koreaans, telefoontoetsen** | **Symbolen** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

Gemaakt op een echte Koreaanse 3DS bij het benoemen van een map in het HOME-menu. De andere afbeeldingen op deze pagina komen uit een emulator:

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

Enkele van de symboolpagina's:

| Valuta en pijlen | Muzieknoten, sterren en breuken | Oost-Aziatische leestekens |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **Wiskunde** | **3DS-knoppen en pictogrammen** | **Meer knoppen en handen** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

Talen kiezen in **Multilingual Keyboard Settings**:

![Multilingual Keyboard Settings](../images/settings-nl.png) ![Language of the app](../images/settings-languages.png)

## Functies

- Koreaans (2-beolsik, Cheonjiin), Engels, Japans (romaji, 50-klankentabel, telefoontoetsen), Chinees (pinyin, zhuyin, cangjie), Russisch, Europese letters met accenten, symbolen en 3DS-pictogrammen
- Omzetting naar kanji en Chinees zonder internetverbinding
- Eén download voor systemen uit alle regio's, voor oudere modellen en voor New 3DS / 2DS
- Een instellingen-app, **Multilingual Keyboard Settings**, in 12 talen
- Er wordt niets in het systeemgeheugen (NAND) geschreven. Verwijder één map op de SD-kaart en het originele toetsenbord is terug. Ontbreekt er een lettertype dat de app nodig heeft, dan vraagt de app het eerst en installeert daarna het originele van Nintendo's updateserver (wifi nodig). Is het Koreaanse lettertype van het systeem vervangen door een ander dat het toetsenbord niet kan gebruiken, dan biedt de app aan om het origineel terug te zetten (testfunctie). Alleen in deze twee gevallen schrijft de app in het systeemgeheugen, en alleen als je akkoord gaat.

## Installatie in het kort

1. Je hebt een systeem nodig met [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Download de zip bij **Releases** en kopieer `luma` en `3ds` naar de hoofdmap van de SD-kaart.
3. Houd SELECT ingedrukt terwijl je het systeem aanzet, zet **Enable game patching** aan en druk op START.
4. Open **Multilingual Keyboard Settings** in de Homebrew Launcher, kies je talen en sla op.

**Gebruik je al een ander aangepast toetsenbord,** bijvoorbeeld [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)? Ons toetsenbord werkt ook als dat geïnstalleerd is; alleen het uiterlijk is anders. Conflicten blijven mogelijk: werkt iets niet goed, verwijder dat andere toetsenbord dan volgens [de eigen verwijderinstructies](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). Verwijder de toetsenbordtitel niet zomaar met FBI. Deel 6 van de handleiding legt beide manieren uit.

## Geteste systemen

| Systeem | Systeemversie | Luma3DS | Wat er getest is |
|---|---|---|---|
| New 3DS (VS) | 11.17.0-50U | 13.3.3 | deze versie: mapnamen in het HOME-menu, tabblad Phone, tabblad met symbolen |
| Oudere 3DS (Korea) | 11.16.0-42K | 13.5 | een iets oudere versie: mapnamen, Systeeminstellingen, internetbrowser, Multilingual Keyboard Settings |

De teksten van de instellingen-app zijn na deze tests herzien. De nieuwe teksten zijn alleen in een emulator gecontroleerd.

**Verder is er niets op een echt systeem getest.** Japanse, Europese / Australische, Chinese en Taiwanese systemen zijn alleen in een emulator geprobeerd. Andere modellen en andere versies van het systeem of van Luma3DS zijn niet geprobeerd.

Probeer je het op een ander systeem, laat ons dan in een issue weten hoe het ging.

## Geen bestanden van Nintendo

Het toetsenbord leest tijdens gebruik de afbeeldingen, geluiden en letters van het originele toetsenbord uit je eigen systeem. Ze zitten niet in deze repository en niet in de download. (De schermafbeeldingen laten alleen zien hoe het er op een systeem uitziet.) Voeg zulke bestanden niet toe aan issues.

## Hoe het werkt

Hoe ons programma de plaats van het originele toetsenbord inneemt, hoe het de afbeeldingen in je systeem gebruikt en hoe toetsaanslagen in elke taal tekst worden.

**[Lees hoe het werkt](../how-it-works/nl.md)**

## Voor ontwikkelaars

Zie [docs/BUILD.md](../BUILD.md) (in het Engels).

| Map | Inhoud |
|---|---|
| `applet/` | het toetsenbord zelf |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | invoer-engine (zuiver C99, werkt ook op een pc) en scripts voor de woordenboeken |
| `tools/` | maakt de bestanden voor de SD-kaart |
| `tests/` | tests die op een pc draaien |

## Licentie

De code valt onder de [MIT License](../../LICENSE). Bibliotheken en woordenboeken hebben hun eigen licenties: [THIRD_PARTY.md](../../THIRD_PARTY.md), [ime/DICTIONARIES.md](../../ime/DICTIONARIES.md).

Dit is een onofficieel fanproject. Het wordt niet gemaakt of ondersteund door Nintendo. Nintendo 3DS is een handelsmerk van Nintendo. Gebruik op eigen risico en maak een back-up.
