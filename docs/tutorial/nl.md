# Meertalig toetsenbord voor Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · **Nederlands** · [Русский](ru.md)

Dit programma vervangt het schermtoetsenbord van de 3DS. Het ziet eruit als het origineel, opent op dezelfde plekken (spellen, HOME-menu, Systeeminstellingen, internetbrowser) en kan in veel meer talen typen.

![Meertalig toetsenbord voor Nintendo 3DS](../images/keyboard-nl.png)

- Koreaans, Engels, Japans, Chinees (pinyin, zhuyin, cangjie), Russisch en Europese letters met accenten
- Omzetting naar kanji en Chinees, symbolen en 3DS-pictogrammen
- Eén download voor alle regio's, voor oudere modellen en voor New 3DS / 2DS
- Er wordt niets in het systeemgeheugen (NAND) geschreven. Verwijder één map en het originele toetsenbord is terug

## 1. Wat je nodig hebt

- Een systeem met **Luma3DS** (custom firmware). Heb je dat nog niet, volg dan eerst [3ds.hacks.guide](https://3ds.hacks.guide/)
- Ongeveer 40 MB vrije ruimte op de SD-kaart
- Een manier om bestanden naar de SD-kaart te kopiëren (kaartlezer of FTP-app)

## 2. Maak een back-up

Kopieer de map `luma` van je SD-kaart naar je pc. Heb je nog nooit een NAND-back-up met GodMode9 gemaakt, dan is dit een goed moment om dat te doen; bewaar die back-up op een veilige plek.

## 3. Installeren

1. Download `multilingual-keyboard-3ds-v1.1.zip` van de pagina Releases en pak het uit.
2. Zet het systeem uit en plaats de SD-kaart in je pc.
3. Kopieer de mappen `luma` en `3ds` uit de zip naar de hoofdmap van de SD-kaart. Voeg de mappen samen als daarom wordt gevraagd.
4. Plaats de SD-kaart weer in het systeem. **Houd SELECT ingedrukt** terwijl je het systeem aanzet.
5. Zet in het Luma3DS-menu **Enable game patching** aan en druk op START om op te slaan.
6. Open een plek waar je tekst invoert, bijvoorbeeld de naam van een map in het HOME-menu. Het nieuwe toetsenbord verschijnt.

De zip bevat een map voor elke regio. Het systeem gebruikt alleen de map van zijn eigen regio; de andere mag je laten staan.

## 4. Kies je talen

1. Open de Homebrew Launcher en start **Multilingual Keyboard Settings**.
2. Tik op een regel om hem te kiezen en tik nog eens om hem aan of uit te zetten. Met ▲▼ verander je de volgorde, met [Eerste] zet je hem op de eerste plaats.
3. Tik op **Opslaan**. De eerste keer kan dit een paar seconden duren, omdat letters van andere landen worden klaargezet.
4. Tik op **Uitproberen** om het te testen. De taal van deze app verander je met [Taal].

![Multilingual Keyboard Settings](../images/settings-nl.png)

## 5. Gebruik

- **Wereldboltoets** of **L / R**: volgende taal. Als er ruimte is, staan er boven de toetsen ook knoppen per taal
- **B** wist, **Y** is een spatie, **START** is OK, **SELECT** is Annuleren, links en rechts verplaatsen de cursor
- Japans en Chinees: typ de uitspraak en tik op een woord in de rij boven de toetsen
- Engels, symbolen, pictogrammen en letters van volle breedte zijn altijd beschikbaar

## 6. Als je al een ander aangepast toetsenbord hebt geïnstalleerd

Voorbeeld: [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). Het wordt met FBI geïnstalleerd en vervangt het originele toetsenbord in het systeem. Ons toetsenbord haalt zijn afbeeldingen en kleuren uit het toetsenbord in het systeem. Laat je het aangepaste toetsenbord staan, dan zie je dus de kleuren en sommige teksten daarvan. Je hebt twee mogelijkheden.

**Ons toetsenbord werkt ook als het andere geïnstalleerd is.** Conflicten blijven mogelijk: werkt iets niet goed, verwijder dan het aangepaste toetsenbord zoals hieronder beschreven.

> **Verwijder de titel van het toetsenbord niet zomaar met FBI.** Spellen en het HOME-menu zouden dan geen enkel toetsenbord meer kunnen openen. Verwijder hem alleen als de handleiding van dat project het vraagt, en volg die dan helemaal tot het einde.

**Makkelijke manier:** laat het aangepaste toetsenbord staan en installeer het onze zoals hierboven beschreven. Alles werkt, alleen het uiterlijk is anders.

**Terug naar het originele uiterlijk:** verwijder eerst het aangepaste toetsenbord met de handleiding van zijn eigen project. Voor Coool Custom Keyboard:

1. Open het deel [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) op de pagina van het project en houd het open terwijl je bezig bent.
2. **Eerste methode, de makkelijkste:** open FBI, kies SD, ga naar `gm9/customkyb`, kies `Keyboard_Original.cia` en installeer het. Dit bestand is gemaakt toen het aangepaste toetsenbord werd geïnstalleerd.
3. **Is dat bestand er niet meer**, gebruik dan de tweede of derde methode op dezelfde pagina. De derde zet het originele toetsenbord over het aangepaste heen, zonder iets te verwijderen. De tweede verwijdert eerst het toetsenbord, dus je moet meteen daarna de systeemupdate in de herstelmodus afmaken.
4. Start het systeem opnieuw. Het originele toetsenbord hoort nu te verschijnen. Heb je ons toetsenbord al geïnstalleerd, zet dan ter controle Enable game patching even uit.
5. Installeer nu ons toetsenbord zoals hierboven beschreven.

Deze stappen komen van de pagina van dat project en we hebben ze niet zelf geprobeerd. Staat er op de pagina iets anders, volg dan de pagina. Gebruik je een ander aangepast toetsenbord? Zoek bij dat project naar de handleiding om het te verwijderen. Is die er niet, gebruik dan de makkelijke manier.

## 7. Uitzetten of verwijderen

Verwijder of hernoem de map van je regio op de SD-kaart. De volgende keer dat je het systeem aanzet, is het originele toetsenbord terug. Je instellingen staan in `3ds/ukbd`; die map mag je ook verwijderen.

| Regio | Map |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. Als er iets misgaat

**Het toetsenbord ziet er hetzelfde uit als eerst**  
Controleer of Enable game patching aan staat en of de bestanden direct in `luma/titles/` staan en niet in een extra map daarbinnen.

**Het systeem loopt vast als het toetsenbord wordt geopend**  
Houd de POWER-knop ingedrukt om het systeem uit te zetten. In de map van je regio mogen alleen `code.bin` en `exheader.bin` staan. Verwijder andere bestanden, zoals `code.ips` of een map `romfs` van een andere patch.

**Letters zijn onleesbaar of verschijnen als ?**  
Verwijder de map `3ds/ukbd/cache` en tik in Multilingual Keyboard Settings nog eens op Opslaan. Ontbreekt er een lettertype dat de app nodig heeft, dan vraagt de app het eerst en installeert daarna het originele van Nintendo's updateserver (wifi nodig). Is het Koreaanse lettertype van het systeem vervangen door een ander dat het toetsenbord niet kan gebruiken, dan biedt de app aan om het origineel terug te zetten (testfunctie). Alleen in deze twee gevallen schrijft de app in het systeemgeheugen, en alleen als je akkoord gaat.

**Er verschijnen geen kanji of Chinese woorden**  
De map `3ds/ukbd/dict` ontbreekt. Kopieer hem uit de zip.

**Ik wil opnieuw beginnen**  
Verwijder `3ds/ukbd/config.ini`.

## 9. Geteste systemen

Op echte systemen is alleen hiermee getest:

| Systeem | Systeemversie | Luma3DS | Wat er getest is |
|---|---|---|---|
| New 3DS (VS) | 11.17.0-50U | 13.3.3 | Mapnamen in het HOME-menu, tabblad Phone, tabblad met symbolen |
| Oudere 3DS (Korea) | 11.16.0-42K | 13.5 | Met een iets oudere versie van het toetsenbord: mapnamen, Systeeminstellingen, internetbrowser, de instellingen-app |

**Verder is er niets op een echt systeem getest.** Andere regio's, modellen en versies zijn hooguit in een emulator of simulatie geprobeerd. Maak eerst een back-up van de SD-kaart en laat ons in een issue weten hoe het ging. De automatische reparatie uit versie 1.1 is alleen op een pc getest, niet op een systeem.
