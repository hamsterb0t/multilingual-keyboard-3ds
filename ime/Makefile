# Host build + tests.
CC      ?= gcc
PYTHON  ?= python
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -Wpedantic -Werror -finput-charset=UTF-8
SRC      = $(wildcard src/*.c)
HDR      = include/ime.h src/ime_internal.h
INC      = -Iinclude -Isrc
FIXTURES = build/fixture_ja.imd build/fixture_zh.imd build/fixture_abbr.imd build/fixture_cj.imd

.PHONY: test test-dict test-fuzz sanitize fuzz lib dicts clean
test: build/test_ime build/test_model $(FIXTURES) build/fixture_multi.imd
	./build/test_ime build
	./build/test_model build

build/test_ime: $(SRC) tests/test_ime.c $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) $(SRC) tests/test_ime.c -o $@

build/fixture_%.imd: tests/fixtures/%.tsv scripts/dict/imdict.py
	@mkdir -p build
	$(PYTHON) -I scripts/dict/imdict.py $< $@

# reference-model tests (exhaustive 2beol/cheonjiin, IME_FULL contract, many-block dictionary)
build/test_model: $(SRC) tests/test_model.c $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) $(SRC) tests/test_model.c -o $@

# synthetic dictionary with ~20 blocks (the hand-written fixtures fit in one)
build/fixture_multi.imd: tests/gen_multiblock.py scripts/dict/imdict.py
	@mkdir -p build
	$(PYTHON) -I tests/gen_multiblock.py build/fixture_multi.tsv
	$(PYTHON) -I scripts/dict/imdict.py build/fixture_multi.tsv $@

# fuzz harness without libFuzzer: random inputs from the fixtures (any C99 compiler)
test-fuzz: build/fuzz_ime $(FIXTURES)
	./build/fuzz_ime 200000

build/fuzz_ime: $(SRC) tests/fuzz_ime.c $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) $(SRC) tests/fuzz_ime.c -o $@

# AddressSanitizer + UndefinedBehaviorSanitizer (Linux gcc/clang; e.g. make sanitize CC=clang)
SANFLAGS ?= -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all
sanitize: $(FIXTURES) build/fixture_multi.imd
	$(CC) -std=c99 $(SANFLAGS) $(INC) $(SRC) tests/test_ime.c -o build/test_ime_san
	$(CC) -std=c99 $(SANFLAGS) $(INC) $(SRC) tests/test_model.c -o build/test_model_san
	$(CC) -std=c99 $(SANFLAGS) $(INC) $(SRC) tests/fuzz_ime.c -o build/fuzz_ime_san
	./build/test_ime_san build
	./build/test_model_san build
	./build/fuzz_ime_san 50000

# libFuzzer (clang): make fuzz FUZZ_TIME=300
FUZZ_CC   ?= clang
FUZZ_TIME ?= 60
fuzz: build/fuzz_ime $(FIXTURES)
	$(FUZZ_CC) -std=c99 -g -O1 -DIME_LIBFUZZER -fsanitize=fuzzer,address,undefined $(INC) $(SRC) tests/fuzz_ime.c -o build/fuzz_ime_lf
	@mkdir -p build/fuzz_corpus
	./build/fuzz_ime seeds build/fuzz_corpus
	./build/fuzz_ime_lf -max_total_time=$(FUZZ_TIME) -max_len=8192 build/fuzz_corpus

# conversion tests against the real generated dictionaries (dict/out, see docs/DICTIONARIES.md)
test-dict: build/test_dict
	./build/test_dict dict/out

build/test_dict: $(SRC) tests/test_dict.c $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) $(SRC) tests/test_dict.c -o $@

dicts:
	$(PYTHON) -I scripts/dict/fetch_sources.py
	$(PYTHON) -I scripts/dict/build_dicts.py

# static library for a cross compiler, e.g.
#   make lib CC=arm-none-eabi-gcc AR=arm-none-eabi-ar   (devkitARM, 3DS)
#   make lib CC=powerpc-eabi-gcc AR=powerpc-eabi-ar     (devkitPPC, Wii U)
OBJ = $(patsubst src/%.c,build/%.o,$(SRC))
lib: $(OBJ)
	$(AR) rcs build/libhangulime.a $(OBJ)

build/%.o: src/%.c $(HDR)
	@mkdir -p build
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

clean:
	rm -rf build
