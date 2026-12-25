# Host (PC) unit tests for the pure-C parts of the applet: LZ11 / DARC / MSBT readers (applet/source/lfmt.c), the
# UTF helpers (applet/source/utf16.h), the font cache block size checks (applet/source/xfcheck.h) and pictures (xfpix.h), the capture-block
# copy of the open / close animation (applet/source/capture.h) and the BCLYT / BCLAN layout runtime
# (applet/source/lyt.c, built against the no-op citro3d / libctru stand-ins in stub3ds/).
# No devkitPro needed:  make -C tests/host   (gcc or clang; ASan + UBSan on)
# CFLAGS from the environment or the command line replace only the optimisation / debug defaults; the warning and
# sanitizer flags (SANFLAGS) are always added.
CC       ?= cc
SRC      := ../../applet/source
CFLAGS   ?= -O1 -g
SANFLAGS := -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
ALLFLAGS  = -std=c11 $(CFLAGS) $(SANFLAGS) -I$(SRC)
TESTS    := test_lfmt test_utf16 test_xfcheck test_xfpix test_capture test_lyt

all: run
build: $(TESTS)
test_lfmt: test_lfmt.c $(SRC)/lfmt.c $(SRC)/lfmt.h check.h
	$(CC) $(ALLFLAGS) -o $@ test_lfmt.c $(SRC)/lfmt.c
test_utf16: test_utf16.c $(SRC)/utf16.h check.h
	$(CC) $(ALLFLAGS) -o $@ test_utf16.c
test_xfcheck: test_xfcheck.c $(SRC)/xfcheck.h check.h
	$(CC) $(ALLFLAGS) -o $@ test_xfcheck.c
test_xfpix: test_xfpix.c $(SRC)/xfpix.h check.h
	$(CC) $(ALLFLAGS) -o $@ test_xfpix.c
test_capture: test_capture.c $(SRC)/capture.h check.h
	$(CC) $(ALLFLAGS) -o $@ test_capture.c
# lyt.c turns curve values into colours / indices, so float -> int overflow is checked too (not in GCC's -fsanitize=undefined)
test_lyt: test_lyt.c $(SRC)/lyt.c $(SRC)/lyt.h $(SRC)/lfmt.c $(SRC)/lfmt.h stub3ds/*.h stub3ds/stub3ds.c check.h
	$(CC) $(ALLFLAGS) $(if $(findstring -fsanitize,$(SANFLAGS)),-fsanitize=float-cast-overflow) -Istub3ds -o $@ test_lyt.c $(SRC)/lyt.c $(SRC)/lfmt.c stub3ds/stub3ds.c -lm
run: build
	@for t in $(TESTS); do ./$$t || exit 1; done
clean:
	rm -f $(TESTS)
.PHONY: all build run clean
