#!/usr/bin/env python3
"""Writer for the .imd binary dictionary read by src/dict.c.

As a tool:  python -I scripts/dict/imdict.py in.tsv out.imd
    in.tsv: one line per key:  key<TAB>candidate1<TAB>candidate2 ...  (best first)

Format: see the comment at the top of src/dict.c.
"""
import struct
import sys

BLOCK_MAX = 4096
KEY_MAX = 24
CAND_UNITS_MAX = 64


def utf16_units(s):
    return struct.unpack("<%dH" % (len(s.encode("utf-16-le")) // 2), s.encode("utf-16-le"))


def write(path, entries, max_cands=128):
    """entries: dict key(str) -> list of candidate strings, best first."""
    alphabet = sorted({ch for k in entries for ch in k})
    if len(alphabet) > 255 or any(ord(ch) > 0xFFFF for ch in alphabet):
        raise ValueError("key alphabet must be <= 255 BMP symbols")
    sym = {ch: i + 1 for i, ch in enumerate(alphabet)}
    items = []
    for k, cands in entries.items():
        if not k or len(k) > KEY_MAX:
            continue
        seen, cl = set(), []
        for c in cands:
            u = utf16_units(c)
            if not u or len(u) > CAND_UNITS_MAX or c in seen:
                continue
            seen.add(c)
            cl.append(u)
            if len(cl) >= max_cands:
                break
        if cl:
            items.append((bytes(sym[ch] for ch in k), cl))
    items.sort(key=lambda x: x[0])

    blocks, index = [], []
    cur, first, prev = bytearray(), None, b""
    for kb, cl in items:
        def encode(shared):
            out = bytearray([shared, len(kb) - shared]) + kb[shared:]
            body = bytearray()
            n = 0
            for u in cl:
                piece = bytes([len(u)]) + struct.pack("<%dH" % len(u), *u)
                if 3 + len(kb) + len(body) + len(piece) > BLOCK_MAX:
                    break  # entry too large for one block: drop the tail
                body += piece
                n += 1
            return out + bytes([n]) + body
        shared = 0
        while shared < min(len(prev), len(kb), 255) and prev[shared] == kb[shared]:
            shared += 1
        e = encode(shared if cur else 0)
        if cur and len(cur) + len(e) > BLOCK_MAX:
            blocks.append(bytes(cur))
            index.append(first)
            cur, first = bytearray(), None
            e = encode(0)
        if first is None:
            first = kb
        cur += e
        prev = kb
    if cur:
        blocks.append(bytes(cur))
        index.append(first)

    header = b"IMD1" + struct.pack("<HHIIIB3x", 1, 0, len(blocks), 0, len(items), len(alphabet))
    header += struct.pack("<%dH" % len(alphabet), *[ord(c) for c in alphabet])
    index_off = len(header)
    data_off = index_off + 32 * len(blocks)
    idx = bytearray()
    off = data_off
    for b, k in zip(blocks, index):
        idx += struct.pack("<IHB", off, len(b), len(k)) + k.ljust(25, b"\0")
        off += len(b)
    header = header[:12] + struct.pack("<I", index_off) + header[16:]
    with open(path, "wb") as f:
        f.write(header)
        f.write(idx)
        for b in blocks:
            f.write(b)
    return {"keys": len(items), "blocks": len(blocks), "bytes": off, "alphabet": len(alphabet)}


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    entries = {}
    with open(sys.argv[1], encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            k, *cands = line.split("\t")
            entries.setdefault(k, []).extend(cands)
    print(sys.argv[2], write(sys.argv[2], entries))


if __name__ == "__main__":
    main()
