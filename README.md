**English** · [한국어](docs/readme/ko.md) · [日本語](docs/readme/ja.md) · [简体中文](docs/readme/zh_cn.md) · [繁體中文](docs/readme/zh_tw.md) · [Français](docs/readme/fr.md) · [Deutsch](docs/readme/de.md) · [Italiano](docs/readme/it.md) · [Español](docs/readme/es.md) · [Português](docs/readme/pt.md) · [Nederlands](docs/readme/nl.md) · [Русский](docs/readme/ru.md)

# Multilingual Keyboard for Nintendo 3DS

Replaces the on-screen keyboard of the 3DS with one that looks the same but types many more languages, in games, the HOME Menu, System Settings and the browser.

**[Step-by-step guide](docs/tutorial/en.md)**: how to install and use it, with pictures.

| Korean | Japanese | Chinese |
|---|---|---|
| ![Korean](docs/images/type-korean.png) | ![Japanese](docs/images/type-japanese.png) | ![Chinese](docs/images/type-chinese.png) |
| **Russian** | **Korean, phone keys** | **Symbols** |
| ![Russian](docs/images/type-russian.png) | ![Korean, phone keys](docs/images/type-cheonjiin.png) | ![Symbols](docs/images/type-symbols.png) |

Captured on a real Korean 3DS while naming a folder in the HOME Menu. The other pictures on this page are from an emulator:

![English](docs/images/real-english.png) ![Korean, phone keys](docs/images/real-cheonjiin.png)

Some of the symbol pages:

| Currency and arrows | Music notes, stars and fractions | East Asian punctuation |
|---|---|---|
| ![Currency and arrows](docs/images/symbols-currency.png) | ![Music notes, stars and fractions](docs/images/symbols-music.png) | ![East Asian punctuation](docs/images/symbols-cjk.png) |
| **Mathematics** | **3DS buttons and icons** | **More buttons and hands** |
| ![Mathematics](docs/images/symbols-math.png) | ![3DS buttons and icons](docs/images/symbols-icons.png) | ![More buttons and hands](docs/images/symbols-hands.png) |

Choosing languages in **Multilingual Keyboard Settings**:

![Multilingual Keyboard Settings](docs/images/settings-en.png) ![Language of the app](docs/images/settings-languages.png)

## What it does

- Korean (2-beolsik, Cheonjiin), English, Japanese (romaji, 50-sound table, phone keys), Chinese (pinyin, zhuyin, cangjie), Russian, European accents, symbols and 3DS icons
- Kanji and Chinese conversion that works without an internet connection
- One download for consoles of every region, old and New 3DS / 2DS
- A settings app, **Multilingual Keyboard Settings**, in 12 languages
- Nothing is written to the console's NAND. Delete one folder on the SD Card to get the original keyboard back. If a font the app needs is missing from the console, the app asks first and then installs Nintendo's original one from its update server (Wi-Fi needed). If the console's Korean font was replaced by another one that the keyboard cannot use, the app offers to restore the original (test feature). These are the only times it writes to the console's memory, and only after you agree.

## Install in short

1. You need a console with [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Download the zip from **Releases** and copy `luma` and `3ds` to the root of the SD Card.
3. Hold SELECT while turning the console on, switch on **Enable game patching** and press START.
4. Open **Multilingual Keyboard Settings** from the Homebrew Launcher, choose your languages and save.

**Already using another custom keyboard,** for example [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)? Our keyboard also works with it installed; only the look differs. Conflicts are still possible, so if something does not work properly, remove it by following [its own uninstall guide](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). Do not simply delete the keyboard title with FBI. Section 6 of the guide explains both ways.

## What has been tested

| Console | System | Luma3DS | What was tested |
|---|---|---|---|
| New 3DS, USA | 11.17.0-50U | 13.3.3 | this version: folder names in the HOME Menu, Phone tab, symbols tab |
| Older 3DS, Korea | 11.16.0-42K | 13.5 | a slightly earlier version: folder names, System Settings, Internet Browser, Multilingual Keyboard Settings |

The wording on the settings app's screens was revised after these tests. The new wording was checked in an emulator only.

**Nothing else has been tested on a real console.** Japanese, European / Australian, Chinese and Taiwanese consoles were tried in an emulator only. Other models and other versions of the system or of Luma3DS were not tried.

If you try it on another console, please open an issue and say how it went.

## No Nintendo files inside

The keyboard reads the pictures, sounds and letters of the original keyboard from your own console while it runs. Neither this repository nor the download contains them. (The screenshots only show how it looks on a console.) Please do not attach such files to issues.

## How it works

How our program takes the place of the original keyboard, how it uses the pictures in your console, and how keys become text in each language.

**[Read how it works](docs/how-it-works/en.md)**

## For developers

See [docs/BUILD.md](docs/BUILD.md).

| Folder | Content |
|---|---|
| `applet/` | the keyboard itself |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | typing engine (plain C99, works on a PC too) and dictionary scripts |
| `tools/` | makes the files for the SD Card |
| `tests/` | tests that run on a PC |

## License

The code is under the [MIT License](LICENSE). Libraries and dictionaries have their own licenses: [THIRD_PARTY.md](THIRD_PARTY.md), [ime/DICTIONARIES.md](ime/DICTIONARIES.md).

This is an unofficial fan project. It is not made or supported by Nintendo. Nintendo 3DS is a trademark of Nintendo. Use it at your own risk and keep a backup.
