# Multilingual Keyboard for Nintendo 3DS

[한국어](ko.md) · **English** · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

This app replaces the on-screen keyboard of the 3DS. It looks like the original keyboard and opens in the same places (games, the HOME Menu, System Settings, Internet Browser), but it can type many more languages.

![Multilingual Keyboard for Nintendo 3DS](../images/keyboard-en.png)

- Korean, English, Japanese, Chinese (Pinyin, Zhuyin, Cangjie), Russian and accented European letters
- Kanji and Chinese character conversion, symbols and 3DS icons
- One download for consoles of every region, both older models and New 3DS / 2DS
- Nothing is written to the console's own memory (NAND). Delete one folder to get the original keyboard back

## 1. What you need

- A console with **Luma3DS** (custom firmware). If you do not have it yet, follow [3ds.hacks.guide](https://3ds.hacks.guide/) first
- About 40 MB of free space on the SD Card
- A way to copy files to the SD Card (a card reader or an FTP app)

## 2. Make a backup

Copy the `luma` folder of your SD Card to your PC. If you have never made a NAND backup with GodMode9, now is a good time to make one. Keep it somewhere safe.

## 3. Install

1. Download `multilingual-keyboard-3ds-v1.1.zip` from the Releases page and unzip it.
2. Turn the console off and put the SD Card into your PC.
3. Copy the folders `luma` and `3ds` from the zip to the root of the SD Card. If you are asked, choose to merge the folders.
4. Put the SD Card back. **Hold SELECT** while you turn the console on.
5. In the Luma3DS menu, turn on **Enable game patching**, then press START to save.
6. Open any place where you can type, for example renaming a folder on the HOME Menu. If the new keyboard appears, it worked.

The zip contains one folder for each region. The console uses only the folder of its own region, so you can leave the others where they are.

## 4. Choose your languages

1. Open the Homebrew Launcher and start **Multilingual Keyboard Settings**.
2. Touch a line to select it, and touch it again to switch that language on or off. ▲▼ changes the order, and [Default] makes the selected language the first one.
3. Touch **Save**. The first time, this can take a few seconds while letters for other languages are prepared.
4. Touch **Try keyboard** to test the keyboard. You can change the language of this app with [Language].

![Multilingual Keyboard Settings](../images/settings-en.png)

## 5. How to use it

- **Globe key** or **L / R**: switch to the next language. If there is room, a button for each language also appears above the keys
- **B** deletes, **Y** is a space, **START** is OK, **SELECT** is Cancel, left and right move the cursor
- Japanese and Chinese: type the reading, then touch a word in the row above the keys
- English, symbols, icons and full-width letters are always available

## 6. If another custom keyboard is already installed

Example: [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). It is installed with FBI and replaces the original keyboard inside the console. Our keyboard takes its pictures and colors from the keyboard inside the console, so while the custom keyboard is installed, you will see its colors and some of its labels. You have two choices.

**Our keyboard also works while the custom keyboard is installed.** Conflicts are still possible, so if something does not work properly, remove the custom keyboard as described below.

> **Do not simply delete the keyboard title with FBI.** Games and the HOME Menu might then not be able to open any keyboard at all. Delete it only if the custom keyboard's own removal guide tells you to, and then follow that guide to the end.

**Easy way:** keep the custom keyboard and install ours as described above. Everything works; only the look is different.

**Back to the original look:** first remove the custom keyboard by following the guide of its own project. For Coool Custom Keyboard:

1. Open [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) on the project's page and keep it open while you work.
2. **First method, the easiest:** open FBI, choose SD, go to `gm9/customkyb`, choose `Keyboard_Original.cia` and install it. This is the original keyboard, saved as a file when the custom keyboard was installed.
3. **If that file is gone**, use the second or third method on the same page. The third method puts the original keyboard back over the custom one without deleting anything. The second method deletes the keyboard first, so right after it you must complete the system update in recovery mode.
4. Restart the console. The original keyboard should appear. If you have already installed our keyboard, turn off Enable game patching for a moment to check.
5. Now install our keyboard as described above.

These steps are taken from that project's page; we have not tried them ourselves. If the page says something different, follow the page. Using a different custom keyboard? Look for the removal guide of that keyboard's own project. If there is none, use the easy way.

## 7. Turn it off or remove it

On the SD Card, delete or rename the folder for your console's region (see the table below). The original keyboard is back the next time you turn the console on. Your settings are in `3ds/ukbd`; you can delete that folder too.

| Region | Folder |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. If something goes wrong

**The keyboard looks the same as before**  
Check that Enable game patching is on, and that the files are in `luma/titles/` directly and not in a folder inside it.

**The console freezes when the keyboard opens**  
Hold down the POWER button to turn the console off. The folder for your region must contain only `code.bin` and `exheader.bin`. Delete any other files there, such as `code.ips` or a `romfs` folder from another patch.

**Letters look broken or appear as ?**  
Delete the folder `3ds/ukbd/cache`, then touch Save in Multilingual Keyboard Settings again. If a font the app needs is missing from the console, the app asks first and then installs Nintendo's original one from its update server (Wi-Fi needed). If the console's Korean font was replaced by another one that the keyboard cannot use, the app offers to restore the original (test feature). These are the only times it writes to the console's memory, and only after you agree.

**No kanji or Chinese words appear**  
The folder `3ds/ukbd/dict` is missing. Copy it from the zip.

**I want to start over**  
Delete `3ds/ukbd/config.ini`.

## 9. Tested consoles

Only these real consoles were used for testing:

| Console | System version | Luma3DS | What was tested |
|---|---|---|---|
| New 3DS (USA) | 11.17.0-50U | 13.3.3 | Folder names in the HOME Menu, Phone tab, symbols tab |
| Older 3DS (Korea) | 11.16.0-42K | 13.5 | With a slightly earlier version of the keyboard: folder names in the HOME Menu, System Settings, Internet Browser, Multilingual Keyboard Settings |

**Nothing else has been tested on a real console.** Other regions, models and versions were only tried in an emulator or a simulation, or not at all. Back up your SD Card first, and please open an issue to tell us how it went. The automatic repair added in version 1.1 was only tested on a PC, not on a console.
