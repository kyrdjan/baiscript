# Bug-hunt rounds

The 30 rounds run in December 2026. Each `rNN.py` targets one area of the language;
`hunt.py` compiles every case optimized and with `-O0` and reports crashes, sanitizer
errors, differences between the two, and wrong output or messages. `cgen.py` writes the
same program in C so gcc can be the oracle; `mut.py` corrupts the IDE samples to stress
error recovery.

    python3 r05.py                       # one round
    BAIC_ASAN=/path/to/baic-asan python3 r01.py
    python3 mut.py 1500 11               # 1500 corrupted samples, seed 11

Build a sanitizer compiler with:

    gcc -O1 -g -fsanitize=address,undefined -Isrc -o baic-asan src/util.c src/semantic.c \
        src/optimize.c src/tac.c src/mips.c src/sim.c src/driver.c src/parser.tab.c src/lexer.yy.c src/main.c

Some cases record behaviour by design (a warning instead of an error, an infinite loop that
the simulator stops), so a few "problems" are expected; see the round's comments.
