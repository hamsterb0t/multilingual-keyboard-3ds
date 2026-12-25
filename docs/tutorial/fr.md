# Clavier multilingue pour Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · **Français** · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Ce programme remplace le clavier virtuel de la 3DS. Il ressemble à l'original, s'ouvre aux mêmes endroits (jeux, menu HOME, Paramètres de la console, navigateur) et permet de saisir du texte dans beaucoup plus de langues.

![Clavier multilingue pour Nintendo 3DS](../images/keyboard-fr.png)

- Coréen, anglais, japonais, chinois (pinyin, zhuyin, cangjie), russe et lettres accentuées européennes
- Conversion en kanji et en caractères chinois, symboles et icônes de la 3DS
- Un seul téléchargement pour toutes les régions et tous les modèles, anciens comme New 3DS / 2DS
- Rien n'est écrit dans la mémoire interne de la console (NAND). Il suffit de supprimer un dossier pour retrouver le clavier d'origine

## 1. Ce qu'il vous faut

- Une console avec **Luma3DS** (custom firmware). Si vous ne l'avez pas encore, suivez d'abord [3ds.hacks.guide](https://3ds.hacks.guide/)
- Environ 40 Mo libres sur la carte SD
- Un moyen de copier des fichiers sur la carte SD (lecteur de cartes ou application FTP)

## 2. Faites une sauvegarde

Copiez le dossier `luma` de votre carte SD sur votre PC. Si vous n'avez jamais fait de sauvegarde de la NAND avec GodMode9, c'est le bon moment ; conservez-la en lieu sûr.

## 3. Installation

1. Téléchargez `multilingual-keyboard-3ds-v1.1.zip` depuis la page Releases et décompressez-le.
2. Éteignez la console et insérez la carte SD dans votre PC.
3. Copiez les dossiers `luma` et `3ds` de l'archive à la racine de la carte SD. Si on vous le demande, fusionnez les dossiers.
4. Remettez la carte SD dans la console. **Maintenez SELECT** enfoncé en allumant la console.
5. Dans le menu Luma3DS, activez **Enable game patching**, puis appuyez sur START pour enregistrer.
6. Ouvrez un endroit où l'on saisit du texte, par exemple le nom d'un dossier du menu HOME. Le nouveau clavier apparaît.

L'archive contient un dossier par région. La console n'utilise que celui de sa région ; vous pouvez laisser les autres.

## 4. Choisir vos langues

1. Ouvrez le Homebrew Launcher et lancez **Multilingual Keyboard Settings**.
2. Touchez une ligne pour la sélectionner, puis touchez-la de nouveau pour l'activer ou la désactiver. ▲▼ change l'ordre, et [Défaut] la place en premier.
3. Touchez **Sauvegarder**. La première fois, cela peut prendre quelques secondes, le temps de préparer les caractères des autres pays.
4. Touchez **Essayer** pour faire un essai. La langue de cette application se change avec [Langue].

![Multilingual Keyboard Settings](../images/settings-fr.png)

## 5. Utilisation

- **Touche globe** ou **L / R** : langue suivante. S'il y a la place, des boutons par langue apparaissent aussi au-dessus des touches
- **B** efface, **Y** est l'espace, **START** valide, **SELECT** annule, gauche et droite déplacent le curseur
- Japonais et chinois : saisissez la prononciation, puis touchez un mot dans la ligne au-dessus des touches
- L'anglais, les symboles, les icônes et les caractères pleine largeur sont toujours disponibles

## 6. Si vous avez déjà installé un autre clavier personnalisé

Exemple : [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). Ce clavier s'installe avec FBI et remplace le clavier d'origine à l'intérieur de la console. Le nôtre reprend les images et les couleurs du clavier présent dans la console : vous verriez donc les couleurs et certains textes du clavier personnalisé. Vous avez deux possibilités.

**Notre clavier fonctionne aussi quand le clavier personnalisé est installé.** Des conflits restent toutefois possibles : si quelque chose ne fonctionne pas correctement, retirez le clavier personnalisé comme expliqué plus bas.

> **Ne supprimez pas simplement le titre du clavier avec FBI.** Les jeux et le menu HOME pourraient ne plus pouvoir ouvrir aucun clavier. Ne le supprimez que si le guide de désinstallation de ce clavier vous le demande, et suivez alors ce guide jusqu'au bout.

**Méthode simple :** gardez-le et installez le nôtre comme expliqué plus haut. Tout fonctionne ; seul l'aspect est différent.

**Retrouver l'aspect d'origine :** retirez d'abord le clavier personnalisé en suivant le guide de son propre projet. Pour Coool Custom Keyboard :

1. Ouvrez la partie [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) sur la page du projet et gardez-la ouverte pendant toute la procédure.
2. **Première méthode, la plus simple :** ouvrez FBI, choisissez SD, allez dans `gm9/customkyb`, sélectionnez `Keyboard_Original.cia` et installez-le. Ce fichier a été créé lors de l'installation du clavier personnalisé.
3. **Si ce fichier n'existe plus**, utilisez la deuxième ou la troisième méthode de la même page. La troisième installe le clavier d'origine par-dessus, sans rien supprimer. La deuxième supprime d'abord le clavier : vous devez donc, juste après, aller jusqu'au bout de la mise à jour du système en mode de récupération.
4. Redémarrez la console. Le clavier d'origine doit apparaître. Si vous avez déjà installé le nôtre, désactivez un moment Enable game patching pour vérifier.
5. Installez maintenant notre clavier comme expliqué plus haut.

Ces étapes viennent de la page de ce projet ; nous ne les avons pas essayées nous-mêmes. Si la page indique autre chose, suivez la page. Vous utilisez un autre clavier personnalisé ? Cherchez le guide de désinstallation de son propre projet. S'il n'y en a pas, utilisez la méthode simple.

## 7. Désactiver ou supprimer

Supprimez ou renommez le dossier de votre région sur la carte SD. Le clavier d'origine revient au prochain démarrage de la console. Vos réglages se trouvent dans `3ds/ukbd` ; vous pouvez aussi supprimer ce dossier.

| Région | Dossier |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. En cas de problème

**Le clavier est le même qu'avant**  
Vérifiez que l'option Enable game patching est activée et que les fichiers se trouvent directement dans `luma/titles/`, et non dans un sous-dossier supplémentaire.

**La console se bloque à l'ouverture du clavier**  
Maintenez le bouton POWER pour l'éteindre. Le dossier de votre région ne doit contenir que `code.bin` et `exheader.bin`. Supprimez les autres fichiers, comme `code.ips` ou un dossier `romfs` d'un autre patch.

**Des caractères s'affichent mal ou sous forme de « ? »**  
Supprimez le dossier `3ds/ukbd/cache`, puis touchez de nouveau Sauvegarder dans Multilingual Keyboard Settings. Si une police nécessaire manque sur la console, l'application demande d'abord votre accord, puis installe celle d'origine depuis le serveur de mise à jour de Nintendo (Wi-Fi requis). Si la police coréenne de la console a été remplacée par une autre que le clavier ne peut pas utiliser, l'application propose de rétablir celle d'origine (fonction en test). Ce sont les seuls cas où elle écrit dans la mémoire de la console, et seulement avec votre accord.

**Aucun kanji ni mot chinois n'apparaît**  
Le dossier `3ds/ukbd/dict` est manquant. Copiez-le depuis l'archive.

**Je veux repartir de zéro**  
Supprimez `3ds/ukbd/config.ini`.

## 9. Consoles testées

Les essais sur de vraies consoles ont été faits uniquement avec :

| Console | Version du système | Luma3DS | Ce qui a été testé |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Noms de dossiers dans le menu HOME, onglet Phone, onglet des symboles |
| Ancienne 3DS (Corée) | 11.16.0-42K | 13.5 | Avec une version un peu plus ancienne du clavier : noms de dossiers, Paramètres de la console, Navigateur Internet, application de réglages |

**Rien d'autre n'a été testé sur une vraie console.** Les autres régions, modèles et versions ont au mieux été essayés dans un émulateur ou par simulation. Faites d'abord une sauvegarde de la carte SD, et ouvrez une issue pour nous dire comment cela s'est passé. La réparation automatique ajoutée dans la version 1.1 n'a été testée que sur PC, pas sur une console.
