# BaiScript compiler - build with:  make        (native command-line compiler: ./baic)
#                                   make wasm   (WebAssembly module for the IDE)
CC      ?= gcc
CFLAGS  ?= -O2 -Wall -Wno-unused-function
SRC      = src/util.c src/semantic.c src/optimize.c src/tac.c src/mips.c src/sim.c src/driver.c
GEN      = src/parser.tab.c src/lexer.yy.c

all: baic

src/parser.tab.c src/parser.tab.h: src/parser.y
	bison -d -Wall -o src/parser.tab.c src/parser.y

src/lexer.yy.c: src/lexer.l src/parser.tab.h
	flex -o src/lexer.yy.c src/lexer.l

baic: $(SRC) $(GEN) src/main.c src/bai.h
	$(CC) $(CFLAGS) -Isrc -o $@ $(SRC) $(GEN) src/main.c

# WebAssembly (clang + wasi-libc); the IDE loads baiscript.wasm
WASM_CC     ?= clang
WASI_SYSROOT ?= /usr
WASM_FLAGS  = --target=wasm32-wasi --sysroot=$(WASI_SYSROOT) -nostdinc \
              -isystem $(WASI_SYSROOT)/include/wasm32-wasi -isystem $(shell $(WASM_CC) -print-resource-dir)/include \
              -O2 -mexec-model=reactor -Wl,--export=malloc -Wl,--export=free -Wl,-z,stack-size=16777216

wasm: baiscript.wasm
baiscript.wasm: $(SRC) $(GEN) src/wasm.c src/bai.h
	$(WASM_CC) $(WASM_FLAGS) -Isrc -o $@ $(SRC) $(GEN) src/wasm.c

test: baic
	./tests/run_tests.sh

clean:
	rm -f baic baiscript.wasm $(GEN) src/parser.tab.h

.PHONY: all wasm test clean
