# How Multilingual Keyboard works

**English** · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

This page explains how the keyboard gets into the console, how it can look like the original without containing it, and how typing works. You do not need it to use the keyboard. For that, see the [guide](../tutorial/en.md).

## 1. The keyboard is a program of its own

On a 3DS the on-screen keyboard is not part of a game. It is a small separate program in the console's memory (NAND), a so-called **library applet**. When a game, the HOME Menu or System Settings need some text, they pause, start this applet and wait for the answer. That is why replacing **one** program changes the keyboard everywhere the system keyboard is used. Games that draw their own keyboard are not affected.

Each region has its own keyboard title:

| Region | Title ID |
|---|---|
| Japan | `000400300000C002` |
| USA | `000400300000C802` |
| Europe, Australia | `000400300000D002` |
| China | `000400300000D802` |
| Korea | `000400300000DE02` |
| Taiwan | `000400300000E402` |

## 2. How it is replaced without touching the NAND

[Luma3DS](https://github.com/LumaTeam/Luma3DS) looks into `luma/titles/<title ID>/` when it loads a program (setting **Enable game patching**). Two files there replace the program in memory:

- `code.bin`: our program. It is the same for every region.
- `exheader.bin`: the description the system reads before it starts a program: how large its parts are, which system services it may use and how important it is compared with other programs.

Both are made by `tools/make_exheader.py` from our own program only. The data part of the original keyboard, its **RomFS**, is not replaced. So our program runs with the pictures, sounds and texts of the original beside it, as if they were its own.

Without the folder on the SD Card, Luma3DS starts the original keyboard again.

## 3. The conversation with the game

The system defines how a program and its keyboard talk to each other. Our keyboard has to say the same things in the same order as the original:

```
game                                   keyboard
 │  "I need you" + size of its picture    │
 │ ─────────────────────────────────────→ │
 │      "here is memory for your picture" │
 │ ←───────────────────────────────────── │
 │  "start" + rules + shared memory       │
 │ ─────────────────────────────────────→ │  you type
 │      "is this text all right?"         │  (only if the game wants to check)
 │ ←────────────────────────────────────→ │
 │      text + which button was pressed   │
 │ ←───────────────────────────────────── │
```

The rules tell the keyboard how many letters are allowed, what the buttons are called, which characters are forbidden, whether the text may be empty and whether it is a password. Our keyboard obeys them like the original.

The small things matter here. A few that only showed on a real console:

- System Settings load the keyboard in advance and may never use it. It has to wait without a time limit and close at once when told to, or the screen stays black.
- All library applets share about 6 MB of memory. A game can open the keyboard again the moment it closes, so ours gives its memory back before it tells the game that it is done. If there is still too little, the next one waits up to 3 seconds.
- Over a game the keyboard lowers its own priority. Otherwise the music behind it would crackle.

## 4. It looks like the original because it uses the original's files

The RomFS of the keyboard has files in Nintendo's layout formats: BCLYT (what is where on a screen), BCLIM (pictures), BCLAN (animations), MSBT (texts) and BCWAV (sounds), packed in archives. Our program contains its own small readers for these formats, written from descriptions of the formats (`lyt.c`, `lfmt.c`, `bcwav.c`). When the keyboard opens, it

1. reads the key layouts and pictures from the RomFS,
2. draws them with the graphics chip,
3. writes other letters on the keys,
4. adds what the original does not have, such as the globe key, which is drawn by our program.

The six regions have nearly the same boards, but with other names for the parts and some keys in other places. They are brought to the names and places of the Korean one, so that the rest of the program is the same for every region.

That is why the download contains no pictures or sounds of Nintendo, and why the keyboard shows its button texts in the language of your console.

## 5. Letters the console does not have

A console has one shared font in memory, with the letters of its own region. A US console has no Hangul in it, a Korean one no Chinese characters. The other fonts are in the NAND too, but each has about 3 MB unpacked, more than the keyboard has room for. So:

1. The font is unpacked once, piece by piece, into a file on the SD Card (`3ds/ukbd/cache`). **Multilingual Keyboard Settings** does this when you save; otherwise the keyboard does it at the first use. If [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) has already made such files, those are used.
2. Only the tables stay in memory (about 50 KB): which character is where, and how wide it is.
3. The picture of a letter is read from the SD Card when it is needed, and kept in a small sheet with the letters used last.

For each character the shared font is asked first, then the others, in an order that fits the language: simplified Chinese first with pinyin, traditional Chinese first with zhuyin and cangjie.

A game, however, shows your text with the shared font only. The keyboard can type characters that a game then shows as a box or a question mark. [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) helps with that for games of other regions.

Also, the Korean font has only about 2,350 common syllables, not all 11,172. If you type a syllable it lacks, the keyboard writes the part that can be shown and the rest as a single letter, as the original does: 닏 becomes 니ㄷ.

## 6. From keys to text

The typing engine in `ime/` is separate from the screen. It gets one key at a time and keeps two things: text that is finished, and text that is still being put together (underlined on the screen). It asks for no memory while running and can be tested on a PC.

**Korean, 2-beolsik.** A syllable has a first consonant, a vowel and perhaps a last consonant. The engine remembers these three and decides with each key:

| Key | State | Why |
|---|---|---|
| ㄱ | ㄱ | first consonant |
| ㅏ | 가 | vowel |
| ㄱ | 각 | for now the last consonant |
| ㅏ | 가 + 가 | a vowel needs a first consonant, so the last ㄱ moves to the next syllable |

Backspace goes back one key, not one syllable, as long as the syllable is not finished.

**Korean, Cheonjiin.** Vowels are put together from three strokes (ㅣ ㆍ ㅡ), and consonant keys step through their letters when pressed again: ㄱ → ㅋ → ㄲ. The engine keeps the row of strokes and letters and runs it through the 2-beolsik rules again after each key.

**Japanese.** Romaji become kana first (`k` + `a` → か). With the 50-sound table and the phone keys you type kana directly. The kana are the **reading**, which is then looked up in the dictionary.

**Chinese.** Pinyin, zhuyin or cangjie codes are the reading. With pinyin the first letter of each syllable is enough for words of two or more syllables: a second dictionary has these short forms.

**Russian** letters are in their usual places. For **European accents** there are dead keys (`´` then `e` → é).

## 7. Conversion without internet

For Japanese and Chinese the keyboard shows a list of candidates for the reading. The order is:

1. words that fit the whole reading, common ones first,
2. for Japanese, the reading itself in hiragana and katakana,
3. words that fit only the beginning. If you choose one, the rest of the reading stays and is converted next.

The dictionaries are up to 15 MB in size, far too much for the memory. So they have a format of their own (`.imd`):

- The entries are sorted by reading and cut into blocks of at most 4 KB.
- An index holds the first reading of each block. The engine halves the index again and again until one block is left, and reads only that block from the SD Card.
- Neighbours in a sorted list start alike, so each entry only says how many letters it shares with the one before, and then holds the rest. This makes the file smaller.

In this way a search needs only a few short reads and about 5 KB of memory. Where the words come from is written in [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Settings

**Multilingual Keyboard Settings** writes the chosen languages, their order and the one to start with to `3ds/ukbd/config.ini`. The keyboard reads this file each time it opens, so no restart is needed. The app keeps lines it does not know, and writes the new file completely before it replaces the old one.

What you type is given only to the program that asked for it. The keyboard does not save it and does not connect to the internet.

## 9. Limits

- A program that checks its text itself can still refuse characters that the keyboard can type.
- Another mod that also puts a `code.bin` into the same folders cannot be used at the same time. A mod that is installed as a changed keyboard title can: our program then runs with the pictures of that mod, which is why only the look differs.
- What was tested on a real console, and what was not, is in the [README](../../README.md#what-has-been-tested).

## Where to find it in the source code

| Subject | File |
|---|---|
| opening, closing, keys, screen | `applet/source/main.c` |
| layouts and pictures | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| letters of other fonts | `applet/source/xfont.c` |
| sounds | `applet/source/snd.c`, `applet/source/bcwav.c` |
| Korean | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| Japanese, Chinese | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| candidates and dictionaries | `ime/src/reading.c`, `ime/src/dict.c` |
| files for Luma3DS | `tools/make_exheader.py` |
