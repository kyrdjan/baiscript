# Checking the compiler against the real EduMIPS64

`RunBai.java` runs a `.s` file through EduMIPS64's own parser and CPU with no window,
prints the program's output, and writes the machine words EduMIPS64 assembled to `<file>.edumips.hex`.
`compiler/tests/edumips_check.py` compiles each test program, runs it here and in EduMIPS64,
and compares the output and every machine-code word, with the branch delay slot off and on.

Build (needs a JDK and the EduMIPS64 source from https://github.com/EduMIPS64/edumips64):

    SRC=path/to/edumips64/src/main/java/org/edumips64
    find $SRC/core $SRC/utils -name "*.java" | grep -v /utils/cli/ > files.txt
    echo RunBai.java >> files.txt
    javac -nowarn -d out @files.txt
    cd ../../compiler && python3 tests/edumips_check.py tests/programs/*.bai
