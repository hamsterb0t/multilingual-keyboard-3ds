# Host tests for the pure helpers of applet/source (no devkitARM needed).
# The engine test builds the engine in ime/ the applet Makefile also uses.
CC      := gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer
IME_DIR ?= ../../ime
IME_SRC := $(filter-out $(IME_DIR)/src/dict_stdio.c,$(wildcard $(IME_DIR)/src/*.c))

.PHONY: all test clean
all: test

test_uilogic: test_uilogic.c ../../applet/source/uilogic.h
	$(CC) $(CFLAGS) -I../../applet/source -o $@ test_uilogic.c

test_cand_preview: test_cand_preview.c ../../applet/source/uilogic.h $(IME_SRC)
	$(CC) $(CFLAGS) -I../../applet/source -I$(IME_DIR)/include -I$(IME_DIR)/src -o $@ test_cand_preview.c $(IME_SRC)

test_cfgkeep: test_cfgkeep.c ../../settings/source/cfgkeep.h
	$(CC) $(CFLAGS) -I../../settings/source -o $@ test_cfgkeep.c

test_savefile: test_savefile.c ../../settings/source/savefile.h
	$(CC) $(CFLAGS) -I../../settings/source -o $@ test_savefile.c

test_uitext: test_uitext.c ../../settings/source/uitext.h
	$(CC) $(CFLAGS) -I../../settings/source -o $@ test_uitext.c

test_ciahead: test_ciahead.c ../../settings/source/ciahead.h
	$(CC) $(CFLAGS) -I../../settings/source -o $@ test_ciahead.c

test: test_uilogic test_cand_preview test_cfgkeep test_savefile test_uitext test_ciahead
	./test_uilogic
	./test_cand_preview
	./test_cfgkeep
	./test_savefile
	./test_uitext
	./test_ciahead

clean:
	rm -f test_uilogic test_cand_preview test_cfgkeep test_savefile test_uitext test_ciahead
