# BaiScript: compiler and IDE

BaiScript is a small C-like, integer-only language with Bisaya keywords
(`ENTEGER`, `PRENT`, `KUNG`, `KUNDILI`, `SAMTANG`, `UG`, `OR`, `DILI`).
This package holds a complete compiler built with **Lex (Flex) and Yacc (Bison)** that
translates BaiScript to **MIPS64 assembly that runs in EduMIPS64**, plus a browser IDE.

```
source --> Lexer (Flex) --> Parser (Bison, LALR(1)) --> AST
       --> Symbol table + semantic analysis
       --> Optimizer (constant folding, dead branches)
       --> Three-address code (+ peephole)
       --> MIPS64 code generator (EduMIPS64 syntax)
       --> Assembler (machine code)
       --> Simulator (runs the machine words, prints the output)
```

## Use the IDE

Online: deployed on Vercel from this repository (`vercel.json` serves the `ide/` folder).

Offline: open `ide/index.html` in Chrome, Edge or Firefox. Nothing to install, and it works offline:
the real C compiler runs inside the page as WebAssembly.

The four panes:

- **Source Code**: an editor with syntax highlighting. Errors and warnings are marked on their lines.
- **Output**: what the program prints.
- **Target Code (MIPS64)**: the assembly, with Copy and Save buttons.
- **Machine Code**: the address, hex word and binary fields of each instruction. Click a row to jump to its source line.

The tabs below the panes show each phase: Problems, Tokens, Syntax Tree, Symbol Table,
Intermediate Code (before and after optimization), Data Memory and Statistics.

Nothing compiles until you press Compile & Run (Ctrl+Enter or F5, from anywhere on the page). After you edit the code, a "Changes not compiled yet" note appears until you compile again. The editor keeps your indentation on Enter, indents after `{`, and Tab/Ctrl+Z work as expected.

## Run the output in EduMIPS64

1. Save the Target Code (Save button, or Copy into a file such as `program.s`).
2. In EduMIPS64: File > Open, pick the file, then Execute > Run (F4).
3. The output appears in EduMIPS64's Input/Output window.

Every test program was run through EduMIPS64's own parser and CPU (see `tools/edumips-check`).
Both the output and every machine-code word matched, with the branch delay slot off and on.

## Build the command-line compiler

You need gcc (or clang), flex, bison and make.
- **Linux or WSL:** `sudo apt install build-essential flex bison`
- **macOS:** `brew install flex bison`
- **Windows without WSL:** use MSYS2 and run `pacman -S gcc flex bison make`.

```
cd compiler
make                 # builds ./baic
./baic program.bai   # compiles, writes program.s, runs it, prints the output
./baic -S program.bai        # compile only
./baic --tac program.bai     # also print the three-address code
./baic -O0 program.bai       # no optimizations
./baic --json program.bai    # every phase as JSON (what the IDE shows)
make test                    # regression tests (100 programs and error cases)
python3 tests/fuzz.py 500 1 prog   # differential fuzzing against gcc (random programs)
python3 tests/fuzz.py 500 1 expr   # differential fuzzing of expressions
make wasm                    # rebuild baiscript.wasm (needs clang + wasi-libc)
python3 ../ide/build_ide.py  # rebuild ide/index.html after changing the compiler
```

The generated `parser.tab.c`, `parser.tab.h` and `lexer.yy.c` are included,
so `gcc` alone can build the compiler if flex and bison are missing.

## Source files

| File | Phase |
|---|---|
| `compiler/src/lexer.l` | Lexical analysis (Flex): keywords, identifiers, literals, operators, comments, lexical errors |
| `compiler/src/parser.y` | Syntax analysis (Bison): the V.3.0 grammar (0 conflicts, no precedence declarations), AST construction, error recovery and friendly messages |
| `compiler/src/semantic.c` | Scoped symbol table and semantic checks |
| `compiler/src/optimize.c` | Constant folding, algebraic identities, short-circuit folding, dead-branch and dead-loop removal |
| `compiler/src/tac.c` | Three-address code generation (jumping code for conditions), peephole pass |
| `compiler/src/mips.c` | MIPS64 code generation, register allocation, data layout, two-pass assembler |
| `compiler/src/sim.c` | MIPS64 simulator that executes the encoded instruction words |
| `compiler/src/driver.c` | Runs every phase and produces the JSON the IDE displays |
| `compiler/src/main.c`, `wasm.c` | Command-line and WebAssembly entry points |

## What the compiler checks

- **Lexical:** invalid characters (with hints such as "use UG for logical AND"), unterminated strings and comments, unknown escapes, numbers too large for 64 bits, decimals.
- **Syntax:** a missing `!` (reported at the end of the previous line, like gcc), an unclosed `{`, KUNDILI without KUNG, assignment to a non-variable, and more. Several errors are reported per compile.
- **Semantic errors:** a variable used before it is declared, a redeclaration in the same block, a declaration used as a bare KUNG/SAMTANG body.
- **Semantic warnings (like gcc -Wall):** a value used before it is assigned, a variable never used (or only changed, never read), `=` used as a condition, a statement with no effect, a useless left side of `,`, division by a constant zero (including expressions such as `x / (1-1)`), integer overflow in constant expressions, an empty `KUNG`/`KUNDILI`/`SAMTANG` body (`KUNG (x) !`), and `PRENT !a!` written for logical NOT.
- **Suggestions:** mistyped or lowercase keywords (`kung`, `KUNDI`), words from C (`if`, `while`, `printf`, `int`, `&&`, `||`, `!a`, `=>`, `<>`) and near-miss variable names get a "did you mean ...?" message.
- **Runtime:** division or remainder by zero stops the program with `Runtime error [line N]`; the IDE marks that line.
- Undeclared variables are reported even when there are syntax errors (like gcc).

## Limits

| Limit | Value | Why |
|---|---|---|
| Instructions | 8,001 | EduMIPS64 compares each instruction's byte address with `CODELIMIT` (32000), so code fits in addresses 0–32000 |
| Data | 32,760 bytes (about 4,000 variables) | `ld`/`sd` reach data through a 16-bit offset |
| Nesting | 1,500 levels | keeps the compiler's recursion safe in the browser |
| Run time | 500 million instructions (command line), 200 million (IDE) | stops infinite loops |
| Output | 1 MB | |
| Strings | ASCII only | EduMIPS64 cannot print other characters |

A PRENT with more than 63 values is split into several printf calls automatically.

## How it was tested

- `tests/run_tests.sh`: 100 regression programs and error cases (outputs and exact messages).
- `tests/fuzz.py`: random programs written both in BaiScript and in C. The compiler's output must match gcc's byte for byte, with and without optimization. Over 8,000 programs and 25,000 expressions passed.
- `tests/edumips_check.py`: runs the generated `.s` in the real EduMIPS64 core and compares the output and every machine word, with the delay slot off and on.
- `tests/wasm_check.js`: the WebAssembly build used by the IDE gives exactly the same results as the native compiler.
- `tests/ide_test.py`: browser checks of the IDE (shortcuts, escaping of HTML in code, scrolling, large files, runtime errors).

## Code generation notes (EduMIPS64 compatibility)

- Variables are 64-bit `.word` cells in `.data`. Temporaries live in r8 to r25 (linear scan) and spill to memory when those run out.
- `PRENT` becomes one `SYSCALL 5` (printf). The format string is built at compile time, and r14 points to the argument block (`prm0` holds the format address, `prm1`... hold the values).
- Every branch and jump is followed by `nop`, so the program is correct whether EduMIPS64's delay-slot option is on or off.
- Only instructions found in every EduMIPS64 version are used (no `DMUL`/`DMOD`, no `ORI` with large values). Large constants are built with `daddiu` + `dsll`.
- EduMIPS64 turns `", "` into `","` and cuts strings at `;` even inside `.asciiz`. Strings with such characters are emitted as `.byte` lists, so they print exactly as written.

## Language reference

See `docs/BaiScript_CFG_v3.docx` (the grammar) and the Language tab in the IDE.
