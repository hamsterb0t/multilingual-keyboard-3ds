"""Make the files Luma3DS needs for every region, from our own applet.elf only (no file of the console is read):

  python -I tools/make_exheader.py --elf applet/applet.elf --out dist/luma/titles [--region USA ...]
  -> <out>/<title id>/code.bin + exheader.bin

exheader.bin tells the system how to load code.bin (sizes of its parts) and what the keyboard may use: the list of services, the
system modules it needs and the kernel permissions. All of it is written down below. The keyboard's screens, sounds and texts stay
in the console and are read from there while the keyboard runs.
"""
from __future__ import annotations

import argparse
import struct
from pathlib import Path

PAGE = 0x1000


def align(n: int, a: int) -> int:
    return (n + a - 1) // a * a


def elf_segments(elf: bytes):
    """Text, read-only data and data of a 32-bit ELF file."""
    if elf[:4] != b"\x7fELF" or elf[4] != 1:
        raise SystemExit("not a 32-bit ELF file")
    phoff, = struct.unpack_from("<I", elf, 0x1C)
    size, count = struct.unpack_from("<HH", elf, 0x2A)
    segs = []
    for i in range(count):
        kind, off, vaddr, _, filesz, memsz, flags, _ = struct.unpack_from("<8I", elf, phoff + i * size)
        if kind == 1 and memsz:
            segs.append({"vaddr": vaddr, "data": elf[off:off + filesz], "memsz": memsz, "flags": flags})
    segs.sort(key=lambda s: s["vaddr"])
    return (next((s for s in segs if s["flags"] & 1), None), next((s for s in segs if s["flags"] == 4), None),
            next((s for s in segs if s["flags"] & 2), None))

# region: (low title id, title version in the header, lowest kernel minor version, version of the ARM9 permissions, services)
_A = "$hioFIO $hostio0 $hostio1 cfg:u fs:USER gsp::Gpu hid:USER ndm:u pxi:dev APT:U csnd:SND".split()
_B = ("APT:U $hioFIO $hostio0 $hostio1 ac:u cam:u cecd:u cfg:u dsp::DSP fs:USER gsp::Gpu hid:USER http:C mic:u nwm::UDS ptm:u "
      "pxi:dev soc:U ssl:C y2r:u csnd:SND").split()
REGIONS = {
    "JPN": (0xC002, 4, 0x2C, 2, _A), "USA": (0xC802, 4, 0x2C, 2, _A), "EUR": (0xD002, 4, 0x2C, 2, _A),
    "KOR": (0xDE02, 1, 0x32, 3, _A), "CHN": (0xD802, 0, 0x2C, 2, _B), "TWN": (0xE402, 0, 0x2C, 2, _B),
}
HIGH = 0x00040030                       # system applets
MODULES = [0x15, 0x17, 0x18, 0x27, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x21, 0x31, 0x22, 0x23]  # 00040130-0000xx02
SVC_ALLOWED = [0xFA9F4E, 0xFFBFFF, 0x003FE7]        # system calls 0x00-0x17, 0x18-0x2F, 0x30-0x47
MAP_IO = [(0x1FF50, 0x1FF58), (0x1FF70, 0x1FF78)]   # pages 1FF50000-, 1FF70000- (DSP memory)
MAP_RO = [(0x1F000, 0x1F600)]                       # pages 1F000000- (video memory)
HANDLES = 0x200
STACK = 0x4000
FS_SDMC_READ, FS_CATEGORY_SYSTEM_APPLET = 0x80, 0x01


def tid(region: str) -> int:
    return HIGH << 32 | REGIONS[region][0]


def kernel_caps(minor: int) -> list[int]:
    caps = [0xF0000000 | i << 24 | m for i, m in enumerate(SVC_ALLOWED)]
    for a, b in MAP_IO:
        caps += [0xFF800000 | a, 0xFF800000 | b]
    for a, b in MAP_RO:
        caps += [0xFF900000 | a, 0xFF900000 | b]
    caps += [0xFF000200, 0xFE000000 | HANDLES, 0xFC000200 | minor]  # memory type BASE, handle table, kernel 2.x
    return caps + [0xFFFFFFFF] * (28 - len(caps))


def exheader(region: str, infos, bss: int) -> bytes:
    """infos: (address, pages, size) of text, read-only data and data."""
    low, ver, minor, arm9, services = REGIONS[region]
    t = tid(region)
    e = bytearray(0x400)
    e[0:5] = b"swkbd"                                       # process name
    struct.pack_into("<H", e, 0x0E, ver)
    for at, i in zip((0x10, 0x20, 0x30), infos):
        struct.pack_into("<3I", e, at, *i)
    struct.pack_into("<I", e, 0x1C, STACK)
    struct.pack_into("<I", e, 0x3C, bss)
    for i, m in enumerate(MODULES):
        struct.pack_into("<Q", e, 0x40 + 8 * i, 0x0004013000000002 | m << 8)
    struct.pack_into("<Q", e, 0x1C8, t)                     # jump id
    struct.pack_into("<Q", e, 0x200, t)
    struct.pack_into("<I4B", e, 0x208, 2, 0, 0, 4, 0x1C)    # needs kernel 2.x; flags, main thread priority
    struct.pack_into("<I", e, 0x248, FS_SDMC_READ | FS_CATEGORY_SYSTEM_APPLET)
    for i, s in enumerate(services):
        e[0x250 + 8 * i:0x258 + 8 * i] = s.encode().ljust(8, b"\0")
    e[0x36F] = 2                                            # resource group: library applets
    struct.pack_into("<28I", e, 0x370, *kernel_caps(minor))
    e[0x3FF] = arm9
    return bytes(e)


def code_of(elf: bytes):
    """(code.bin, infos, bss) of applet.elf."""
    text, ro, data = elf_segments(elf)
    if text is None or ro is None or data is None:
        raise SystemExit("applet.elf: needs text, read-only and data parts")
    code, infos = bytearray(), []
    for s in (text, ro, data):
        if s["vaddr"] != 0x100000 + len(code):
            raise SystemExit("applet.elf: parts do not follow each other")
        n = len(s["data"])
        pages = align(n, PAGE) // PAGE
        code += s["data"] + bytes(pages * PAGE - n)
        infos.append((s["vaddr"], pages, n))
    return bytes(code), infos, data["memsz"] - len(data["data"])


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--elf", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--region", nargs="*", choices=REGIONS, default=list(REGIONS))
    a = ap.parse_args()
    code, infos, bss = code_of(a.elf.read_bytes())
    for r in a.region:
        d = a.out / f"{tid(r):016X}"
        d.mkdir(parents=True, exist_ok=True)
        (d / "code.bin").write_bytes(code)
        (d / "exheader.bin").write_bytes(exheader(r, infos, bss))
        print(r, d, len(code))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
