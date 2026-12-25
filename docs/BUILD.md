# Build

You need [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `3ds-dev` packages, and Python 3.11 or newer. No files from a console are needed.

```
make -C applet
make -C settings
python -I tools/make_release.py --version 1.2
```

The result is `dist/sd` (copy its content to the root of the SD Card) and a zip with the same content.

To include the Japanese and Chinese dictionaries, make them first as described in [ime/DICTIONARIES.md](../ime/DICTIONARIES.md), then:

```
python -I tools/make_release.py --version 1.2 --dict ime/dict/out --dict-sources ime/dict/sources
```

## How the replacement works

See [how-it-works/en.md](how-it-works/en.md). `tools/make_exheader.py` writes `code.bin` and `exheader.bin` for every region from `applet/applet.elf` alone.

## Tests on a PC

You need GCC and make. The tests use made-up data only.

```
make -C ime test
make -C tests/host_cur
make -C tests/host_ime
make -C tests/host_snd
make -C tests/host
```

The tests use AddressSanitizer. GCC for Windows does not have it; there, add `CFLAGS="-std=c11 -O1" SANFLAGS="-std=c11 -Wall"` to the last four commands.
