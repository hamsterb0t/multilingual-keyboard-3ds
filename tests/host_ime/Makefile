# Host test: IME_FULL handling against the engine in ime/.
#   make -C tests/host_ime              (IME=path to override ../../ime)
IME     ?= ../../ime
CC      ?= gcc
CFLAGS  ?= -O1 -g
SANFLAGS = -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all
CPPFLAGS = -I../../applet/source -I$(IME)/include -I$(IME)/src

all: run-test_imefull

test_imefull: test_imefull.c ../../applet/source/imefull.h $(wildcard $(IME)/src/*.c)
	$(CC) $(CFLAGS) $(SANFLAGS) $(CPPFLAGS) -o $@ test_imefull.c $(wildcard $(IME)/src/*.c)

run-test_imefull: test_imefull
	./test_imefull

clean:
	rm -f test_imefull

.PHONY: all clean run-test_imefull
