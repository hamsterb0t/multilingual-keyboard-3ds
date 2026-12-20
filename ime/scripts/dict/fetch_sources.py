#!/usr/bin/env python3
"""Download dictionary sources from their official locations only.

    python -I scripts/dict/fetch_sources.py [dest=dict/sources]

Every file is recorded with its URL and SHA-256 in dest/SOURCES.lock so the
generated dictionaries can be reproduced.  Nothing here is committed: the
sources directory is in .gitignore.
"""
import hashlib
import os
import sys
import urllib.request

MOZC_REV = "add20269d1d3ad433139364dd6f5444c0f3a6c92"     # google/mozc
JIEBA_REV = "67fa2e36e72f69d9134b8a1037b83fbb070b9775"    # fxsjy/jieba master

MOZC = f"https://raw.githubusercontent.com/google/mozc/{MOZC_REV}/"
JIEBA = f"https://raw.githubusercontent.com/fxsjy/jieba/{JIEBA_REV}/"

FILES = [
    # Japanese: Mozc OSS dictionary (IPAdic licence + Okinawa dictionary, see README.txt), Mozc BSD-3
    *[(f"mozc/dictionary{i:02d}.txt", MOZC + f"src/data/dictionary_oss/dictionary{i:02d}.txt") for i in range(10)],
    ("mozc/README.txt", MOZC + "src/data/dictionary_oss/README.txt"),
    ("mozc/LICENSE", MOZC + "LICENSE"),
    # Chinese words: CC-CEDICT (CC BY-SA 4.0), official MDBG export
    ("cedict/cedict_1_0_ts_utf-8_mdbg.txt.gz", "https://www.mdbg.net/chinese/export/cedict/cedict_1_0_ts_utf-8_mdbg.txt.gz"),
    # Chinese word frequencies: jieba dict.txt (MIT)
    ("jieba/dict.txt", JIEBA + "jieba/dict.txt"),
    ("jieba/LICENSE", JIEBA + "LICENSE"),
    # Cangjie codes, readings, frequency: Unicode Unihan database (Unicode License v3)
    ("unihan/Unihan.zip", "https://www.unicode.org/Public/UCD/latest/ucd/Unihan.zip"),
    ("unihan/license.txt", "https://www.unicode.org/license.txt"),
]


def main():
    dest = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "..", "dict", "sources")
    dest = os.path.abspath(dest)
    lock = []
    for rel, url in FILES:
        path = os.path.join(dest, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        if not os.path.exists(path):
            print("GET", url, flush=True)
            req = urllib.request.Request(url, headers={"User-Agent": "dict-fetch/1.0"})
            with urllib.request.urlopen(req, timeout=120) as r, open(path + ".part", "wb") as f:
                while True:
                    b = r.read(1 << 16)
                    if not b:
                        break
                    f.write(b)
            os.replace(path + ".part", path)
        h = hashlib.sha256(open(path, "rb").read()).hexdigest()
        lock.append(f"{h}  {os.path.getsize(path):>10}  {rel}  {url}")
    with open(os.path.join(dest, "SOURCES.lock"), "w", encoding="utf-8") as f:
        f.write("\n".join(lock) + "\n")
    print("\n".join(lock))


if __name__ == "__main__":
    main()
