# Fonctionnement du Clavier multilingue

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · **Français** · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Cette page explique comment le clavier arrive dans la console, comment il peut ressembler à l'original sans le contenir, et comment fonctionne la saisie. Vous n'en avez pas besoin pour utiliser le clavier. Pour cela, consultez le [guide](../tutorial/fr.md).

## 1. Le clavier est un programme à part

Sur une 3DS, le clavier virtuel ne fait pas partie d'un jeu. C'est un petit programme séparé dans la mémoire de la console (NAND), appelé **library applet**. Quand un jeu, le menu HOME ou les Paramètres de la console ont besoin d'un texte, ils se mettent en pause, lancent cette applet et attendent la réponse. C'est pourquoi remplacer **un seul** programme change le clavier partout où le clavier du système est utilisé. Les jeux qui affichent leur propre clavier ne sont pas concernés.

Chaque région a son propre titre de clavier :

| Région | Title ID |
|---|---|
| Japon | `000400300000C002` |
| États-Unis | `000400300000C802` |
| Europe, Australie | `000400300000D002` |
| Chine | `000400300000D802` |
| Corée | `000400300000DE02` |
| Taïwan | `000400300000E402` |

## 2. Comment il est remplacé sans toucher à la NAND

[Luma3DS](https://github.com/LumaTeam/Luma3DS) regarde dans `luma/titles/<title ID>/` quand il charge un programme (réglage **Enable game patching**). Deux fichiers placés là remplacent le programme en mémoire :

- `code.bin` : notre programme. Il est le même pour toutes les régions.
- `exheader.bin` : la description que le système lit avant de lancer un programme : la taille de ses parties, les services système qu'il peut utiliser et son importance par rapport aux autres programmes.

Les deux sont créés par `tools/make_exheader.py` à partir de notre propre programme uniquement. La partie données du clavier d'origine, son **RomFS**, n'est pas remplacée. Notre programme s'exécute donc avec, à côté de lui, les images, les sons et les textes de l'original, comme s'ils étaient les siens.

Sans le dossier sur la carte SD, Luma3DS lance de nouveau le clavier d'origine.

## 3. La conversation avec le jeu

Le système définit la façon dont un programme et son clavier communiquent. Notre clavier doit dire les mêmes choses que l'original, dans le même ordre :

```
jeu                                    clavier
 │  « besoin de toi » + taille de l'image │
 │ ─────────────────────────────────────→ │
 │    « voici la mémoire pour ton image » │
 │ ←───────────────────────────────────── │
 │  « vas-y » + règles + mémoire partagée │
 │ ─────────────────────────────────────→ │  vous tapez
 │    « ce texte convient-il ? »          │  (seulement si le jeu veut vérifier)
 │ ←────────────────────────────────────→ │
 │  texte + bouton sur lequel on a appuyé │
 │ ←───────────────────────────────────── │
```

Les règles indiquent au clavier combien de caractères sont autorisés, comment s'appellent les boutons, quels caractères sont interdits, si le texte peut être vide et s'il s'agit d'un mot de passe. Notre clavier les respecte comme l'original.

Ici, les petits détails comptent. En voici quelques-uns qui ne sont apparus que sur une vraie console :

- Les Paramètres de la console chargent le clavier à l'avance et peuvent ne jamais l'utiliser. Il doit attendre sans limite de temps et se fermer aussitôt qu'on le lui demande, sinon l'écran de la console reste noir.
- Toutes les library applets se partagent environ 6 Mo de mémoire. Un jeu peut rouvrir le clavier à l'instant où il se ferme : le nôtre rend donc sa mémoire avant de dire au jeu qu'il a terminé. S'il y en a encore trop peu, le suivant attend jusqu'à 3 secondes.
- Par-dessus un jeu, le clavier baisse sa propre priorité. Sinon, la musique en arrière-plan grésillerait.

## 4. Il ressemble à l'original parce qu'il utilise les fichiers de l'original

Le RomFS du clavier contient des fichiers aux formats d'écran de Nintendo, regroupés dans des archives : BCLYT (la position de chaque élément sur un écran), BCLIM (images), BCLAN (animations), MSBT (textes) et BCWAV (sons). Notre programme contient ses propres petits lecteurs pour ces formats, écrits à partir de descriptions des formats (`lyt.c`, `lfmt.c`, `bcwav.c`). Quand le clavier s'ouvre, il

1. lit les dispositions des touches et les images dans le RomFS,
2. les dessine avec la puce graphique,
3. écrit d'autres caractères sur les touches,
4. ajoute ce que l'original n'a pas, comme la touche globe, qui est dessinée par notre programme.

Les six régions ont presque les mêmes claviers, mais avec d'autres noms pour leurs éléments et quelques touches à d'autres endroits. Ils sont ramenés aux noms et aux emplacements du clavier coréen, pour que le reste du programme soit le même dans toutes les régions.

C'est pourquoi le téléchargement ne contient aucune image ni aucun son de Nintendo, et pourquoi le clavier affiche les textes de ses boutons dans la langue de votre console.

## 5. Les caractères que la console n'a pas

Une console a en mémoire une seule police partagée, avec les caractères de sa propre région. Celle d'une console américaine ne contient pas de hangul, celle d'une console coréenne pas de caractères chinois. Les autres polices sont aussi dans la NAND, mais chacune occupe environ 3 Mo une fois décompressée, plus que la place dont dispose le clavier. Voici donc la solution :

1. La police est décompressée une seule fois, morceau par morceau, dans un fichier sur la carte SD (`3ds/ukbd/cache`). **Multilingual Keyboard Settings** le fait quand vous sauvegardez ; sinon, le clavier le fait à la première utilisation. Si [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) a déjà créé de tels fichiers, ce sont eux qui sont utilisés.
2. Seules les tables restent en mémoire (environ 50 Ko) : où se trouve chaque caractère, et quelle est sa largeur.
3. L'image d'un caractère est lue sur la carte SD quand elle est nécessaire, puis gardée sur une petite feuille avec les derniers caractères utilisés.

Chaque caractère est d'abord cherché dans la police partagée, puis dans les autres, dans un ordre adapté à la langue : le chinois simplifié d'abord avec le pinyin, le chinois traditionnel d'abord avec le zhuyin et le cangjie.

Un jeu, lui, n'affiche votre texte qu'avec la police partagée. Le clavier peut donc saisir des caractères que le jeu affiche ensuite sous forme de carré ou de point d'interrogation. [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) aide dans ce cas, pour les jeux d'autres régions.

De plus, la police coréenne ne contient qu'environ 2 350 syllabes courantes, et non les 11 172. Si vous saisissez une syllabe qui lui manque, le clavier écrit la partie affichable, puis le reste sous forme de lettre isolée, comme le fait l'original : 닏 devient 니ㄷ.

## 6. Des touches au texte

Le moteur de saisie, dans `ime/`, est séparé de l'écran. Il reçoit une touche à la fois et gère deux choses : le texte terminé, et le texte encore en cours de composition (souligné à l'écran). Il ne demande pas de mémoire pendant son exécution et peut être testé sur un PC.

**Coréen, 2-beolsik.** Une syllabe a une consonne initiale, une voyelle et parfois une consonne finale. Le moteur retient ces trois éléments et décide à chaque touche :

| Touche | État | Pourquoi |
|---|---|---|
| ㄱ | ㄱ | consonne initiale |
| ㅏ | 가 | voyelle |
| ㄱ | 각 | pour l'instant, la consonne finale |
| ㅏ | 가 + 가 | une voyelle a besoin d'une consonne initiale : le dernier ㄱ passe donc à la syllabe suivante |

Tant que la syllabe n'est pas terminée, la touche d'effacement revient en arrière d'une touche, et non d'une syllabe.

**Coréen, Cheonjiin.** Les voyelles se composent de trois traits (ㅣ ㆍ ㅡ), et les touches de consonnes passent d'une lettre à l'autre quand on appuie de nouveau : ㄱ → ㅋ → ㄲ. Le moteur garde la suite de traits et de lettres et lui applique de nouveau les règles du 2-beolsik après chaque touche.

**Japonais.** Les romaji sont d'abord convertis en kana (`k` + `a` → か). Avec le tableau des kana (50 sons) et les touches de style téléphone, vous saisissez directement des kana. Les kana forment la **lecture**, qui est ensuite cherchée dans le dictionnaire.

**Chinois.** Les codes pinyin, zhuyin ou cangjie forment la lecture. Avec le pinyin, la première lettre de chaque syllabe suffit pour les mots de deux syllabes ou plus : un deuxième dictionnaire contient ces formes abrégées.

Les lettres **russes** sont à leur place habituelle. Pour les **accents européens**, il y a des touches mortes (`´` puis `e` → é).

## 7. La conversion sans internet

Pour le japonais et le chinois, le clavier affiche une liste de propositions pour la lecture. L'ordre est le suivant :

1. les mots qui correspondent à toute la lecture, les plus courants d'abord,
2. pour le japonais, la lecture elle-même en hiragana et en katakana,
3. les mots qui ne correspondent qu'au début de la lecture. Si vous en choisissez un, le reste est conservé et converti ensuite.

Les dictionnaires font jusqu'à 15 Mo, bien trop pour la mémoire. Ils ont donc leur propre format (`.imd`) :

- Les entrées sont triées par lecture et réparties en blocs de 4 Ko au maximum.
- Un index contient la première lecture de chaque bloc. Le moteur coupe l'index en deux, encore et encore, jusqu'à ce qu'il ne reste qu'un bloc, et ne lit que ce bloc sur la carte SD.
- Dans une liste triée, les entrées voisines commencent de la même façon : chacune indique donc seulement combien de lettres elle partage avec la précédente, puis contient le reste. Cela réduit la taille du fichier.

Une recherche ne demande ainsi que quelques lectures courtes et environ 5 Ko de mémoire. L'origine des mots est indiquée dans [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Réglages

**Multilingual Keyboard Settings** écrit les langues choisies, leur ordre et la langue de départ dans `3ds/ukbd/config.ini`. Le clavier lit ce fichier à chaque ouverture : aucun redémarrage n'est donc nécessaire. L'application conserve les lignes qu'elle ne connaît pas, et écrit entièrement le nouveau fichier avant de remplacer l'ancien.

Ce que vous saisissez n'est transmis qu'au programme qui l'a demandé. Le clavier ne l'enregistre pas et ne se connecte pas à internet.

## 9. Limites

- Un programme qui vérifie lui-même son texte peut toujours refuser des caractères que le clavier peut saisir.
- Un autre mod qui place lui aussi un `code.bin` dans les mêmes dossiers ne peut pas être utilisé en même temps. Un mod installé sous forme de titre de clavier modifié peut l'être : notre programme s'exécute alors avec les images de ce mod, et c'est pourquoi seul l'aspect est différent.
- Ce qui a été testé sur une vraie console, et ce qui ne l'a pas été, est indiqué dans le [README](../../README.md#what-has-been-tested).

## Où le trouver dans le code source

| Sujet | Fichier |
|---|---|
| ouverture, fermeture, touches, écran | `applet/source/main.c` |
| dispositions et images | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| caractères d'autres polices | `applet/source/xfont.c` |
| sons | `applet/source/snd.c`, `applet/source/bcwav.c` |
| coréen | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| japonais, chinois | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| propositions et dictionnaires | `ime/src/reading.c`, `ime/src/dict.c` |
| fichiers pour Luma3DS | `tools/make_exheader.py` |
