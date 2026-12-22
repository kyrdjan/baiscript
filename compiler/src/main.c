/* main.c - command-line front end:  baic [options] program.bai
 *
 *   baic hello.bai            compile, write hello.s, run, print the output
 *   baic -O0 hello.bai        compile without optimizations
 *   baic -S hello.bai         compile only (write hello.s, do not run)
 *   baic --tac hello.bai      also print the three-address code
 *   baic --json hello.bai     print every phase as JSON (what the IDE uses)
 *   baic -o out.s hello.bai   choose the output file name
 */
#include "bai.h"
#include <stdlib.h>
#include <string.h>

extern char *g_last_asm, *g_last_output, *g_last_run_error, *g_last_tac;

static char *read_file(const char *path, long *len) {
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  char *s = xmalloc(n + 1);
  size_t got = fread(s, 1, n, f);
  s[got] = 0;
  *len = (long)got;
  fclose(f);
  return s;
}

int main(int argc, char **argv) {
  int optimize = 1, run = 1, json = 0, show_tac = 0;
  const char *in = NULL, *out = NULL;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-O0")) optimize = 0;
    else if (!strcmp(argv[i], "-O") || !strcmp(argv[i], "-O1")) optimize = 1;
    else if (!strcmp(argv[i], "-S")) run = 0;
    else if (!strcmp(argv[i], "--json")) json = 1;
    else if (!strcmp(argv[i], "--tac")) show_tac = 1;
    else if (!strcmp(argv[i], "-o") && i + 1 < argc) out = argv[++i];
    else if (argv[i][0] == '-') { fprintf(stderr, "baic: unknown option %s\n", argv[i]); return 2; }
    else in = argv[i];
  }
  if (!in) {
    fprintf(stderr, "usage: baic [-O0] [-S] [--tac] [--json] [-o out.s] program.bai\n");
    return 2;
  }
  long srclen = 0;
  char *src = read_file(in, &srclen);
  if (!src) { fprintf(stderr, "baic: cannot read %s\n", in); return 2; }
  /* a NUL byte would silently end the program text: turn it into U+FFFD, which the lexer reports */
  if ((long)strlen(src) < srclen) {
    char *t = xmalloc(srclen * 3 + 1);
    long k = 0;
    for (long i = 0; i < srclen; i++) {
      if (src[i]) t[k++] = src[i];
      else { t[k++] = (char)0xEF; t[k++] = (char)0xBF; t[k++] = (char)0xBD; }
    }
    t[k] = 0;
    src = t;
  }

  char *j = bai_compile_json(src, optimize, run);
  if (json) { puts(j); return 0; }

  int errors = 0;
  for (int i = 0; i < g_ndiags; i++) {
    Diag *d = &g_diags[i];
    if (d->phase == PH_RUNTIME) continue;
    if (d->sev == SEV_ERROR) errors++;
    fprintf(stderr, "%s:%d:%d: %s: %s\n", in, d->line, d->col, d->sev == SEV_ERROR ? "error" : "warning", d->msg);
  }
  if (errors) {
    fprintf(stderr, "%d error(s); no code generated.\n", errors);
    return 1;
  }
  if (show_tac && g_last_tac) printf("--- three-address code ---\n%s", g_last_tac);

  char outname[1024];
  if (!out) {
    snprintf(outname, sizeof outname, "%s", in);
    char *dot = strrchr(outname, '.');
    if (dot && !strchr(dot, '/')) *dot = 0;
    strncat(outname, ".s", sizeof outname - strlen(outname) - 1);
    out = outname;
  }
  FILE *f = fopen(out, "wb");
  if (!f) { fprintf(stderr, "baic: cannot write %s\n", out); return 2; }
  fputs(g_last_asm ? g_last_asm : "", f);
  fclose(f);
  fprintf(stderr, "wrote %s\n", out);

  if (run) {
    fputs(g_last_output ? g_last_output : "", stdout);
    if (g_last_run_error) { fprintf(stderr, "runtime: %s\n", g_last_run_error); return 3; }
  }
  return 0;
}
