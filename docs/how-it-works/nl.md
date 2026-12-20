# Hoe het meertalige toetsenbord werkt

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · **Nederlands** · [Русский](ru.md)

Deze pagina legt uit hoe het toetsenbord in het systeem komt, hoe het op het origineel kan lijken zonder het te bevatten, en hoe het typen werkt. Om het toetsenbord te gebruiken hoef je dit niet te weten. Daarvoor is er de [handleiding](../tutorial/nl.md).

## 1. Het toetsenbord is een eigen programma

Op een 3DS is het schermtoetsenbord geen onderdeel van een spel. Het is een klein apart programma in het systeemgeheugen (NAND), een zogeheten **library applet**. Als een spel, het HOME-menu of de Systeeminstellingen tekst nodig hebben, pauzeren ze, starten ze deze applet en wachten ze op het antwoord. Daarom is het genoeg om **één** programma te vervangen: het toetsenbord verandert dan overal waar het systeemtoetsenbord wordt gebruikt. Voor spellen die hun eigen toetsenbord tekenen, verandert er niets.

Elke regio heeft zijn eigen toetsenbordtitel:

| Regio | Titel-ID |
|---|---|
| Japan | `000400300000C002` |
| VS | `000400300000C802` |
| Europa, Australië | `000400300000D002` |
| China | `000400300000D802` |
| Korea | `000400300000DE02` |
| Taiwan | `000400300000E402` |

## 2. Hoe het wordt vervangen zonder de NAND aan te raken

[Luma3DS](https://github.com/LumaTeam/Luma3DS) kijkt in `luma/titles/<titel-ID>/` als het een programma laadt (instelling **Enable game patching**). Twee bestanden daar vervangen het programma in het werkgeheugen:

- `code.bin`: ons programma. Het is voor elke regio hetzelfde.
- `exheader.bin`: de beschrijving die het besturingssysteem leest voordat het een programma start: hoe groot de delen zijn, welke systeemdiensten het mag gebruiken en hoe belangrijk het is vergeleken met andere programma's.

Beide worden door `tools/make_exheader.py` alleen uit ons eigen programma gemaakt. Het gegevensdeel van het originele toetsenbord, de **RomFS**, wordt niet vervangen. Ons programma draait dus met de afbeeldingen, geluiden en teksten van het origineel ernaast, alsof ze van hemzelf zijn.

Staat de map niet op de SD-kaart, dan start Luma3DS weer het originele toetsenbord.

## 3. Het gesprek met het spel

Het besturingssysteem bepaalt hoe een programma en zijn toetsenbord met elkaar praten. Ons toetsenbord moet dezelfde dingen in dezelfde volgorde zeggen als het origineel:

```
spel                                   toetsenbord
 │  "ik heb je nodig" + grootte van beeld │
 │ ─────────────────────────────────────→ │
 │       "hier is geheugen voor je beeld" │
 │ ←───────────────────────────────────── │
 │  "start" + regels + gedeeld geheugen   │
 │ ─────────────────────────────────────→ │  jij typt
 │        "is deze tekst in orde?"        │  (alleen als het spel wil controleren)
 │ ←────────────────────────────────────→ │
 │    tekst + welke knop is ingedrukt     │
 │ ←───────────────────────────────────── │
```

De regels vertellen het toetsenbord hoeveel letters zijn toegestaan, hoe de knoppen heten, welke tekens verboden zijn, of de tekst leeg mag zijn en of het een wachtwoord is. Ons toetsenbord houdt zich daaraan, net als het origineel.

Hier komt het aan op kleine dingen. Een paar daarvan kwamen pas op een echt systeem aan het licht:

- De Systeeminstellingen laden het toetsenbord van tevoren en gebruiken het misschien nooit. Het moet zonder tijdslimiet wachten en meteen sluiten als dat wordt gevraagd, anders blijft het scherm zwart.
- Alle library applets delen ongeveer 6 MB geheugen. Een spel kan het toetsenbord opnieuw openen op het moment dat het sluit. Daarom geeft ons toetsenbord zijn geheugen terug voordat het het spel laat weten dat het klaar is. Is er dan nog te weinig, dan wacht het volgende toetsenbord maximaal 3 seconden.
- Opent het toetsenbord over een spel heen, dan verlaagt het zijn eigen prioriteit. Anders zou de muziek erachter kraken.

## 4. Het lijkt op het origineel omdat het de bestanden van het origineel gebruikt

De RomFS van het toetsenbord bevat bestanden in de indelingsformaten van Nintendo: BCLYT (wat waar op een scherm staat), BCLIM (afbeeldingen), BCLAN (animaties), MSBT (teksten) en BCWAV (geluiden), ingepakt in archieven. Ons programma bevat eigen kleine leesprogramma's voor deze formaten, geschreven op basis van beschrijvingen van de formaten (`lyt.c`, `lfmt.c`, `bcwav.c`). Als het toetsenbord opent, doet het programma het volgende:

1. Het leest de toetsindelingen en afbeeldingen uit de RomFS.
2. Het tekent ze met de grafische chip.
3. Het schrijft andere letters op de toetsen.
4. Het voegt toe wat het origineel niet heeft, zoals de wereldboltoets, die door ons programma zelf wordt getekend.

De zes regio's hebben bijna dezelfde toetsenborden, maar met andere namen voor de onderdelen en met sommige toetsen op andere plekken. Ze worden aangepast aan de namen en plekken van het Koreaanse toetsenbord, zodat de rest van het programma voor elke regio hetzelfde is.

Daarom bevat de download geen afbeeldingen of geluiden van Nintendo, en daarom toont het toetsenbord de teksten op de knoppen in de taal van je systeem.

## 5. Letters die het systeem niet heeft

Een systeem heeft één gedeeld lettertype in het werkgeheugen, met de letters van zijn eigen regio. In een Amerikaans systeem zit daar geen hangul in, in een Koreaans systeem geen Chinese tekens. De andere lettertypen staan ook in de NAND, maar elk is uitgepakt ongeveer 3 MB, meer dan waar het toetsenbord ruimte voor heeft. Daarom:

1. Het lettertype wordt één keer, stukje voor stukje, uitgepakt naar een bestand op de SD-kaart (`3ds/ukbd/cache`). **Multilingual Keyboard Settings** doet dit als je opslaat; anders doet het toetsenbord het bij het eerste gebruik. Heeft [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) zulke bestanden al gemaakt, dan worden die gebruikt.
2. Alleen de tabellen blijven in het werkgeheugen (ongeveer 50 KB): welk teken waar staat en hoe breed het is.
3. De afbeelding van een letter wordt van de SD-kaart gelezen als die nodig is, en bewaard in een klein vel met de laatst gebruikte letters.

Voor elk teken wordt eerst in het gedeelde lettertype gezocht en daarna in de andere, in een volgorde die bij de taal past: bij pinyin eerst vereenvoudigd Chinees, bij zhuyin en cangjie eerst traditioneel Chinees.

Een spel toont je tekst echter alleen met het gedeelde lettertype. Het toetsenbord kan tekens typen die een spel daarna als vakje of vraagteken toont. Bij spellen uit andere regio's helpt [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) daarbij.

Ook heeft het Koreaanse lettertype maar ongeveer 2.350 gangbare lettergrepen, niet alle 11.172. Typ je een lettergreep die ontbreekt, dan schrijft het toetsenbord het deel dat kan worden getoond en de rest als losse letter, net als het origineel: 닏 wordt 니ㄷ.

## 6. Van toetsen naar tekst

De invoerengine in `ime/` staat los van het scherm. Hij krijgt één toets tegelijk en houdt twee dingen bij: tekst die klaar is, en tekst die nog wordt samengesteld (onderstreept op het scherm). Hij vraagt tijdens het draaien geen geheugen aan en kan op een pc worden getest.

**Koreaans, 2-beolsik.** Een lettergreep heeft een beginmedeklinker, een klinker en soms een eindmedeklinker. De engine onthoudt deze drie en beslist bij elke toets:

| Toets | Stand | Waarom |
|---|---|---|
| ㄱ | ㄱ | beginmedeklinker |
| ㅏ | 가 | klinker |
| ㄱ | 각 | voorlopig de eindmedeklinker |
| ㅏ | 가 + 가 | een klinker heeft een beginmedeklinker nodig, dus de laatste ㄱ verhuist naar de volgende lettergreep |

De wistoets gaat één toets terug, niet één lettergreep, zolang de lettergreep niet klaar is.

**Koreaans, Cheonjiin.** Klinkers worden samengesteld uit drie streken (ㅣ ㆍ ㅡ), en medeklinkertoetsen gaan naar hun volgende letter als je ze opnieuw indrukt: ㄱ → ㅋ → ㄲ. De engine bewaart de reeks streken en letters en past er na elke toets opnieuw de 2-beolsik-regels op toe.

**Japans.** Romaji worden eerst kana (`k` + `a` → か). Met de 50-klankentabel en de telefoontoetsen typ je kana rechtstreeks. De kana zijn de **lezing**, die daarna in het woordenboek wordt opgezocht.

**Chinees.** Hier zijn pinyin, zhuyin of cangjie-codes de lezing. Bij pinyin zijn de beginletters van de lettergrepen genoeg voor woorden van twee of meer lettergrepen: een tweede woordenboek bevat deze korte vormen.

**Russische** letters staan op hun gewone plek. Voor **Europese accenten** zijn er dode toetsen (`´` en dan `e` → é).

## 7. Omzetten zonder internet

Voor Japans en Chinees toont het toetsenbord een lijst met suggesties voor de lezing. De volgorde is:

1. woorden die bij de hele lezing passen, gangbare eerst,
2. bij Japans de lezing zelf in hiragana en katakana,
3. woorden die alleen bij het begin passen. Kies je zo'n woord, dan blijft de rest van de lezing staan en wordt die als volgende omgezet.

De woordenboeken zijn tot 15 MB groot, veel te veel voor het werkgeheugen. Daarom hebben ze een eigen formaat (`.imd`):

- De items zijn op lezing gesorteerd en verdeeld in blokken van hoogstens 4 KB.
- Een index bevat de eerste lezing van elk blok. De engine halveert de index steeds opnieuw tot er één blok over is, en leest alleen dat blok van de SD-kaart.
- Buren in een gesorteerde lijst lijken aan het begin op elkaar, dus elk item geeft alleen aan hoeveel letters het deelt met het vorige en bevat daarna de rest. Dat maakt het bestand kleiner.

Zo kost een zoekopdracht maar een paar korte leesacties en ongeveer 5 KB geheugen. Waar de woorden vandaan komen, staat in [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Instellingen

**Multilingual Keyboard Settings** schrijft de gekozen talen, hun volgorde en de taal waarmee wordt begonnen naar `3ds/ukbd/config.ini`. Het toetsenbord leest dit bestand elke keer dat het opent, dus opnieuw starten is niet nodig. De app bewaart regels die hij niet kent en schrijft het nieuwe bestand helemaal voordat hij het oude vervangt.

Wat je typt, gaat alleen naar het programma dat erom vroeg. Het toetsenbord slaat het niet op en maakt geen verbinding met internet.

## 9. Beperkingen

- Een programma dat zijn tekst zelf controleert, kan nog steeds tekens weigeren die het toetsenbord kan typen.
- Een andere mod die ook een `code.bin` in dezelfde mappen zet, kun je niet tegelijk gebruiken. Een mod die als gewijzigde toetsenbordtitel is geïnstalleerd, kan wel: ons programma draait dan met de afbeeldingen van die mod, en daarom is alleen het uiterlijk anders.
- Wat op een echt systeem is getest en wat niet, staat in de [README](../../README.md#what-has-been-tested).

## Waar je het vindt in de broncode

| Onderwerp | Bestand |
|---|---|
| openen, sluiten, toetsen, scherm | `applet/source/main.c` |
| indelingen en afbeeldingen | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| letters uit andere lettertypen | `applet/source/xfont.c` |
| geluiden | `applet/source/snd.c`, `applet/source/bcwav.c` |
| Koreaans | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| Japans, Chinees | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| suggesties en woordenboeken | `ime/src/reading.c`, `ime/src/dict.c` |
| bestanden voor Luma3DS | `tools/make_exheader.py` |
