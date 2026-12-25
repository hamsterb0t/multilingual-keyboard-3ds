"""Put the files for the SD card together (after building applet/ and settings/):

  python -I tools/make_release.py --version 1.1 [--dict ime/dict/out --dict-sources ime/dict/sources]

-> dist/sd/ (copy its contents to the root of the SD card) and dist/multilingual-keyboard-3ds-v<version>.zip
Without --dict the Japanese and Chinese conversion dictionaries are left out.
"""
from __future__ import annotations

import argparse
import shutil
import sys
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import make_exheader as mk  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DICTS = ["ja_kanji", "zh_pinyin_s", "zh_pinyin_abbr_s", "zh_zhuyin_t", "zh_cangjie"]  # the ones the keyboard opens
NOTICES = {"LICENSE-mozc-ipadic.txt": "mozc/README.txt", "LICENSE-mozc.txt": "mozc/LICENSE", "LICENSE-jieba.txt": "jieba/LICENSE", "LICENSE-unihan.txt": "unihan/license.txt"}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--version", required=True)
    ap.add_argument("--dict", type=Path)
    ap.add_argument("--dict-sources", type=Path)
    a = ap.parse_args()
    sd = ROOT / "dist" / "sd"
    if sd.exists():
        shutil.rmtree(sd)
    code, infos, bss = mk.code_of((ROOT / "applet" / "applet.elf").read_bytes())
    for r in mk.REGIONS:
        d = sd / "luma" / "titles" / f"{mk.tid(r):016X}"
        d.mkdir(parents=True)
        (d / "code.bin").write_bytes(code)
        (d / "exheader.bin").write_bytes(mk.exheader(r, infos, bss))
    base = sd / "3ds" / "ukbd"
    base.mkdir(parents=True)
    shutil.copy(ROOT / "settings" / "ukbd-settings.3dsx", sd / "3ds" / "ukbd-settings.3dsx")
    for f in ("LICENSE", "THIRD_PARTY.md"):
        shutil.copy(ROOT / f, base / (f if "." in f else f + ".txt"))
    if a.dict:
        out = base / "dict"
        out.mkdir()
        for n in DICTS:
            shutil.copy(a.dict / f"{n}.imd", out)
        for name, src in NOTICES.items():
            shutil.copy(a.dict_sources / src, out / name)
        shutil.copy(ROOT / "ime" / "DICTIONARIES.md", out / "README.md")
    zp = ROOT / "dist" / f"multilingual-keyboard-3ds-v{a.version}.zip"
    with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for f in sorted(p for p in sd.rglob("*") if p.is_file()):
            i = zipfile.ZipInfo(f.relative_to(sd).as_posix(), (2026, 1, 1, 0, 0, 0))    # no clock or PC details in the file
            i.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(i, f.read_bytes())
    print(zp, zp.stat().st_size)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
