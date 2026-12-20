# Dictionaries

The dictionaries (`.imd`) are data files made by the scripts in `ime/scripts/dict` of the source code. They are not under the MIT License of the program. They keep the licenses of the data they were made from.

| File | Content | Made from | License |
|---|---|---|---|
| `ja_kanji.imd` | Japanese reading → kanji and words | Mozc OSS dictionary | IPAdic license (NAIST, ICOT) and public domain (Okinawa dictionary); full text in `LICENSE-mozc-ipadic.txt` |
| `zh_pinyin_s.imd`, `zh_pinyin_abbr_s.imd` | pinyin → simplified Chinese | CC-CEDICT, jieba | CC BY-SA 4.0 |
| `zh_zhuyin_t.imd` | zhuyin → traditional Chinese | CC-CEDICT, jieba | CC BY-SA 4.0 |
| `zh_cangjie.imd` | cangjie code → characters | Unihan, jieba | Unicode License v3 (`LICENSE-unihan.txt`) and MIT (`LICENSE-jieba.txt`) |

## Sources

- **Mozc OSS dictionary**: https://github.com/google/mozc, folder `src/data/dictionary_oss`, commit `add20269d1d3ad433139364dd6f5444c0f3a6c92`.
- **CC-CEDICT**, © MDBG and the CC-CEDICT editors: https://www.mdbg.net/chinese/dictionary?page=cc-cedict, edition of November 2026, [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/).
- **jieba** word frequencies, © 2013 Sun Junyi: https://github.com/fxsjy/jieba, commit `67fa2e36e72f69d9134b8a1037b83fbb070b9775`, MIT License.
- **Unihan**, © Unicode, Inc.: https://www.unicode.org/, version of July 2026, Unicode License v3.

## Changes we made

- Mozc: only reading, word and cost are used; words are sorted by cost, at most 64 for each reading.
- CC-CEDICT: English explanations and tones are removed; words are sorted by jieba frequency, at most 96 for each key. For the zhuyin file the pinyin is converted to zhuyin, for the short form only the first letter of each syllable is kept.
- Unihan: only the cangjie codes are used, sorted by frequency.
- Everything is stored in a compact format of our own (described at the top of `ime/src/dict.c`).

You may share and change the three CC-CEDICT based files under the same CC BY-SA 4.0 license.

## Make them yourself

In the folder `ime`, with Python 3.11 or newer (downloads about 80 MB):

```
python -I scripts/dict/fetch_sources.py
python -I scripts/dict/build_dicts.py
```

The files appear in `ime/dict/out`.
