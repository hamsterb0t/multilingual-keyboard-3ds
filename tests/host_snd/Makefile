# Host unit tests for applet/source/bcwav.c (BCWAV parser/decoder, DARC lister).
# Synthetic data only: no Nintendo files are needed or used.  Run: make -C tests/host_snd
CC ?= gcc
CFLAGS ?= -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all
SRC := ../../applet/source/bcwav.c test_bcwav.c

all: test
test_bcwav: $(SRC) ../../applet/source/bcwav.h
	$(CC) $(CFLAGS) -I../../applet/source -o $@ $(SRC)
test: test_bcwav
	./test_bcwav
clean:
	rm -f test_bcwav
.PHONY: all test clean
