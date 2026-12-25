[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · **Français** · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# Clavier multilingue pour Nintendo 3DS

Remplace le clavier virtuel de la 3DS par un clavier de même apparence qui permet d'écrire dans beaucoup plus de langues, dans les jeux, le menu HOME, les Paramètres de la console et le navigateur.

**[Guide pas à pas](../tutorial/fr.md)** : installation et utilisation, avec des images.

| Coréen | Japonais | Chinois |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **Russe** | **Coréen, touches de téléphone** | **Symboles** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

Captures faites sur une vraie 3DS coréenne en nommant un dossier du menu HOME. Les autres images de cette page viennent d'un émulateur :

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

Quelques pages de symboles :

| Monnaies et flèches | Notes de musique, étoiles et fractions | Ponctuation d'Asie de l'Est |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **Mathématiques** | **Boutons et icônes de la 3DS** | **Autres boutons et mains** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

Choix des langues dans **Multilingual Keyboard Settings** :

![Multilingual Keyboard Settings](../images/settings-fr.png) ![Language of the app](../images/settings-languages.png)

## Fonctions

- Coréen (2-beolsik, Cheonjiin), anglais, japonais (romaji, tableau des 50 sons, touches de téléphone), chinois (pinyin, zhuyin, cangjie), russe, lettres accentuées européennes, symboles et icônes de la 3DS
- Conversion en kanji et en caractères chinois, sans connexion à Internet
- Un seul téléchargement pour toutes les régions et tous les modèles, anciens comme New 3DS / 2DS
- Une application de réglages, **Multilingual Keyboard Settings**, en 12 langues
- Rien n'est écrit dans la mémoire interne de la console (NAND). Il suffit de supprimer un dossier de la carte SD pour retrouver le clavier d'origine. Si une police nécessaire manque sur la console, l'application demande d'abord votre accord, puis installe celle d'origine depuis le serveur de mise à jour de Nintendo (Wi-Fi requis). Si la police coréenne de la console a été remplacée par une autre que le clavier ne peut pas utiliser, l'application propose de rétablir celle d'origine (fonction en test). Ce sont les seuls cas où elle écrit dans la mémoire de la console, et seulement avec votre accord.

## Installation en bref

1. Il vous faut une console avec [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Téléchargez le zip depuis **Releases** et copiez `luma` et `3ds` à la racine de la carte SD.
3. Allumez la console en maintenant SELECT, activez **Enable game patching** et appuyez sur START.
4. Ouvrez **Multilingual Keyboard Settings** depuis le Homebrew Launcher, choisissez vos langues et enregistrez.

**Vous utilisez déjà un autre clavier personnalisé,** par exemple [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard) ? Notre clavier fonctionne aussi quand celui-ci est installé ; seule l'apparence change. Des conflits restent possibles : si quelque chose ne fonctionne pas correctement, retirez l'autre clavier en suivant [ses propres instructions de désinstallation](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). Ne supprimez pas simplement le titre du clavier avec FBI. La section 6 du guide explique les deux possibilités.

## Ce qui a été testé

| Console | Version du système | Luma3DS | Éléments testés |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | cette version : noms de dossiers dans le menu HOME, onglet Phone, onglet des symboles |
| Ancienne 3DS (Corée) | 11.16.0-42K | 13.5 | une version un peu plus ancienne : noms de dossiers, Paramètres de la console, Navigateur Internet, Multilingual Keyboard Settings |

Les textes affichés par l'application de réglages ont été révisés après ces tests. Les nouveaux textes n'ont été vérifiés que dans un émulateur.

**Rien d'autre n'a été testé sur une vraie console.** Les consoles japonaises, européennes / australiennes, chinoises et taïwanaises n'ont été essayées que dans un émulateur. Les autres modèles et les autres versions du système ou de Luma3DS n'ont pas été essayés.

Si vous l'essayez sur une autre console, ouvrez une issue pour nous dire comment cela s'est passé.

## Aucun fichier de Nintendo

Pendant son fonctionnement, le clavier lit les images, les sons et les lettres du clavier d'origine sur votre propre console. Ni ce dépôt ni le téléchargement ne les contiennent. (Les captures d'écran montrent seulement l'aspect sur une console.) Merci de ne pas joindre de tels fichiers à des issues.

## Fonctionnement

Comment notre programme prend la place du clavier d'origine, comment il utilise les images de votre console et comment les touches deviennent du texte dans chaque langue.

**[Lire les explications](../how-it-works/fr.md)**

## Pour les développeurs

Voir [docs/BUILD.md](../BUILD.md) (en anglais).

| Dossier | Contenu |
|---|---|
| `applet/` | le clavier lui-même |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | moteur de saisie (C99 pur, fonctionne aussi sur PC) et scripts des dictionnaires |
| `tools/` | crée les fichiers pour la carte SD |
| `tests/` | tests à exécuter sur PC |

## Licence

Le code est sous [MIT License](../../LICENSE). Les bibliothèques et les dictionnaires ont leurs propres licences : [THIRD_PARTY.md](../../THIRD_PARTY.md), [ime/DICTIONARIES.md](../../ime/DICTIONARIES.md).

Ceci est un projet de fans non officiel. Il n'est ni créé ni pris en charge par Nintendo. Nintendo 3DS est une marque de Nintendo. Utilisez-le à vos propres risques et gardez une sauvegarde.
