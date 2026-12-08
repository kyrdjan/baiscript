/* wasm.c - WebAssembly entry point used by the browser IDE.
 * The IDE instantiates a fresh module for every compile, so there is no
 * state to clean up between runs. */
#include "bai.h"
#include <string.h>

__attribute__((export_name("bai_compile")))
char *bai_compile(const char *src, int optimize, int run) {
  return bai_compile_json(src, optimize, run);
}

__attribute__((export_name("bai_strlen")))
int bai_strlen(const char *s) { return (int)strlen(s); }
