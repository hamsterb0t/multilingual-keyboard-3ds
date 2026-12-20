#!/usr/bin/env python3
"""Build the runtime dictionaries (.imd) from the sources fetched by fetch_sources.py.

    python -I scripts/dict/build_dicts.py [sources=dict/sources] [out=dict/out]

Output (licences: docs/DICTIONARIES.md):
    ja_kanji.imd        hiragana reading -> kanji/words       (Mozc OSS dictionary: IPAdic licence + public domain)
    zh_pinyin_s.imd     toneless pinyin  -> simplified words   (CC-CEDICT CC BY-SA 4.0, ranked by jieba MIT)
    zh_pinyin_t.imd     toneless pinyin  -> traditional words
    zh_pinyin_abbr_s.imd  pinyin initials -> simplified words
    zh_pinyin_abbr_t.imd  pinyin initials -> traditional words
    zh_zhuyin_t.imd     toneless bopomofo -> traditional words
    zh_cangjie.imd      Cangjie codes    -> characters         (Unihan kCangjie, Unicode License v3; ranking jieba)
    zh_quick.imd        Quick (first+last Cangjie code) -> characters
"""
import gzip
import os
import re
import sys
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import imdict  # noqa: E402

KEY_MAX = imdict.KEY_MAX

# ---------------------------------------------------------------- Japanese


def build_ja(src, out):
    best = {}  # reading -> {surface: cost}
    hira = re.compile(r"^[ぁ-ゖー]+$")
    for i in range(10):
        with open(os.path.join(src, "mozc", f"dictionary{i:02d}.txt"), encoding="utf-8") as f:
            for line in f:
                p = line.rstrip("\n").split("\t")
                if len(p) < 5:
                    continue
                reading, cost, surface = p[0], int(p[3]), p[4]
                if not hira.match(reading) or len(reading) > KEY_MAX:
                    continue
                d = best.setdefault(reading, {})
                if surface not in d or cost < d[surface]:
                    d[surface] = cost
    entries = {}
    for reading, d in best.items():
        cands = sorted(d, key=lambda s: (d[s], s))
        entries[reading] = cands
    return imdict.write(os.path.join(out, "ja_kanji.imd"), entries, max_cands=64)

# ---------------------------------------------------------------- Chinese

INITIALS = {"b": "ㄅ", "p": "ㄆ", "m": "ㄇ", "f": "ㄈ", "d": "ㄉ", "t": "ㄊ", "n": "ㄋ", "l": "ㄌ",
            "g": "ㄍ", "k": "ㄎ", "h": "ㄏ", "j": "ㄐ", "q": "ㄑ", "x": "ㄒ", "zh": "ㄓ", "ch": "ㄔ",
            "sh": "ㄕ", "r": "ㄖ", "z": "ㄗ", "c": "ㄘ", "s": "ㄙ"}
FINALS = {"a": "ㄚ", "o": "ㄛ", "e": "ㄜ", "ai": "ㄞ", "ei": "ㄟ", "ao": "ㄠ", "ou": "ㄡ", "an": "ㄢ",
          "en": "ㄣ", "ang": "ㄤ", "eng": "ㄥ", "er": "ㄦ", "ong": "ㄨㄥ", "i": "ㄧ", "ia": "ㄧㄚ",
          "ie": "ㄧㄝ", "iao": "ㄧㄠ", "iu": "ㄧㄡ", "ian": "ㄧㄢ", "in": "ㄧㄣ", "iang": "ㄧㄤ",
          "ing": "ㄧㄥ", "iong": "ㄩㄥ", "io": "ㄧㄛ", "u": "ㄨ", "ua": "ㄨㄚ", "uo": "ㄨㄛ", "uai": "ㄨㄞ",
          "ui": "ㄨㄟ", "uan": "ㄨㄢ", "un": "ㄨㄣ", "uang": "ㄨㄤ", "ueng": "ㄨㄥ", "v": "ㄩ", "ve": "ㄩㄝ",
          "van": "ㄩㄢ", "vn": "ㄩㄣ", "ue": "ㄩㄝ"}
Y_W = {"yi": "ㄧ", "ya": "ㄧㄚ", "yo": "ㄧㄛ", "ye": "ㄧㄝ", "yai": "ㄧㄞ", "yao": "ㄧㄠ", "you": "ㄧㄡ",
       "yan": "ㄧㄢ", "yin": "ㄧㄣ", "yang": "ㄧㄤ", "ying": "ㄧㄥ", "yong": "ㄩㄥ", "yu": "ㄩ", "yue": "ㄩㄝ",
       "yuan": "ㄩㄢ", "yun": "ㄩㄣ", "wu": "ㄨ", "wa": "ㄨㄚ", "wo": "ㄨㄛ", "wai": "ㄨㄞ", "wei": "ㄨㄟ",
       "wan": "ㄨㄢ", "wen": "ㄨㄣ", "wang": "ㄨㄤ", "weng": "ㄨㄥ"}


def zhuyin(syl):
    """toneless pinyin syllable (v = ü) -> bopomofo, or None"""
    if syl in Y_W:
        return Y_W[syl]
    ini = syl[:2] if syl[:2] in INITIALS else syl[:1] if syl[:1] in INITIALS else ""
    fin = syl[len(ini):]
    if ini and not fin:
        return None
    if ini in ("zh", "ch", "sh", "r", "z", "c", "s") and fin == "i":
        return INITIALS[ini]
    if ini in ("j", "q", "x") and fin.startswith("u"):
        fin = "v" + fin[1:]
    if fin not in FINALS:
        return None
    return INITIALS.get(ini, "") + FINALS[fin]


CJK = re.compile(r"^[〇㐀-䶿一-鿿豈-﫿\U00020000-\U0003134f]+$")


def load_jieba(src):
    freq = {}
    with open(os.path.join(src, "jieba", "dict.txt"), encoding="utf-8") as f:
        for line in f:
            p = line.split()
            if len(p) >= 2 and p[1].isdigit():
                freq[p[0]] = max(freq.get(p[0], 0), int(p[1]))
    return freq


def load_cedict(src):
    """yield (trad, simp, [toneless syllables])"""
    pat = re.compile(r"^(\S+) (\S+) \[([^\]]+)\] /")
    with gzip.open(os.path.join(src, "cedict", "cedict_1_0_ts_utf-8_mdbg.txt.gz"), "rt", encoding="utf-8") as f:
        for line in f:
            if line.startswith("#"):
                continue
            m = pat.match(line)
            if not m:
                continue
            trad, simp, py = m.groups()
            if not CJK.match(trad) or not CJK.match(simp):
                continue
            syls = []
            for s in py.lower().replace("u:", "v").split():
                s = re.sub(r"[1-5]$", "", s)
                if not re.match(r"^[a-z]+$", s):
                    syls = None
                    break
                syls.append(s)
            if syls and len(syls) == len(simp):
                yield trad, simp, syls


def build_zh(src, out):
    freq = load_jieba(src)
    groups = {name: {} for name in ("ps", "pt", "as", "at", "zt")}

    def add(g, key, word, w):
        if not key or len(key) > KEY_MAX:
            return
        d = groups[g].setdefault(key, {})
        d[word] = max(d.get(word, -1), w)

    trad_freq = {}
    for trad, simp, syls in load_cedict(src):
        w = freq.get(simp, 0)
        trad_freq[trad] = max(trad_freq.get(trad, 0), w)
        key = "".join(syls)
        add("ps", key, simp, w)
        add("pt", key, trad, w)
        if len(syls) >= 2:
            ab = "".join(s[0] for s in syls)
            add("as", ab, simp, w)
            add("at", ab, trad, w)
        zy = [zhuyin(s) for s in syls]
        if all(zy):
            add("zt", "".join(zy), trad, w)
    names = {"ps": "zh_pinyin_s", "pt": "zh_pinyin_t", "as": "zh_pinyin_abbr_s", "at": "zh_pinyin_abbr_t",
             "zt": "zh_zhuyin_t"}
    stats = {}
    for g, entries in groups.items():
        ranked = {k: sorted(d, key=lambda s: (-d[s], len(s), s)) for k, d in entries.items()}
        cap = 48 if g[0] == "a" else 96
        stats[names[g]] = imdict.write(os.path.join(out, names[g] + ".imd"), ranked, max_cands=cap)
    return stats, trad_freq, freq


def build_cangjie(src, out, trad_freq, freq):
    z = zipfile.ZipFile(os.path.join(src, "unihan", "Unihan.zip"))
    codes, big5 = {}, {}
    for line in z.read("Unihan_DictionaryLikeData.txt").decode("utf-8").splitlines():
        p = line.split("\t")
        if len(p) == 3 and p[1] == "kCangjie":
            codes[chr(int(p[0][2:], 16))] = p[2].strip().lower()
    for line in z.read("Unihan_OtherMappings.txt").decode("utf-8").splitlines():
        p = line.split("\t")
        if len(p) == 3 and p[1] == "kBigFive":
            big5[chr(int(p[0][2:], 16))] = int(re.sub(r"[^0-9A-Fa-f].*", "", p[2].strip()), 16)

    def rank(ch):
        f = max(trad_freq.get(ch, 0), freq.get(ch, 0))
        b = big5.get(ch)
        level = 0 if b is not None and b < 0xC940 else 1 if b is not None else 2
        return (-f, level, ord(ch))

    cj, qk = {}, {}
    for ch, code in codes.items():
        if not re.match(r"^[a-y]{1,5}$", code):
            continue
        cj.setdefault(code, []).append(ch)
        q = code if len(code) == 1 else code[0] + code[-1]
        qk.setdefault(q, []).append(ch)
    cj = {k: sorted(v, key=rank) for k, v in cj.items()}
    qk = {k: sorted(v, key=rank) for k, v in qk.items()}
    return {"zh_cangjie": imdict.write(os.path.join(out, "zh_cangjie.imd"), cj, max_cands=128),
            "zh_quick": imdict.write(os.path.join(out, "zh_quick.imd"), qk, max_cands=128)}


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    src = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "..", "dict", "sources"))
    out = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "..", "..", "dict", "out"))
    os.makedirs(out, exist_ok=True)
    only = sys.argv[3] if len(sys.argv) > 3 else "all"      # all | zh  (skip the slow Japanese build)
    if only == "all":
        print("ja_kanji", build_ja(src, out), flush=True)
    stats, trad_freq, freq = build_zh(src, out)
    for k, v in stats.items():
        print(k, v)
    for k, v in build_cangjie(src, out, trad_freq, freq).items():
        print(k, v)


if __name__ == "__main__":
    main()
