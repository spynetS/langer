#define STB_DS_IMPLEMENTATION
#include "./lexer.c"
#include "./parser.c"
#include "./symbol_table.c"
#include "./llvm.c"

#include <string.h>

/*
  Usage:
    tests              run every suite
    tests <name>...    run only the named suites (lexer, parser, symbol_table,
                       llvm)

  meson registers one test() per suite so a failure points at the module that
  broke instead of at one monolithic "unit tests" entry.
 */

typedef struct {
  const char *name;
  void (*run)(void);
} Suite;

static const Suite suites[] = {
  { "lexer",        test_suite_lexer },
  { "parser",       test_suite_parser },
  { "symbol_table", test_suite_symbol_table },
  { "llvm",         test_suite_llvm },
};

static const size_t suite_count = sizeof(suites) / sizeof(suites[0]);

int main(int argc, char *argv[]) {
  if (argc < 2) {
    for (size_t i = 0; i < suite_count; i++)
      MU_RUN_SUITE(suites[i].run);
  }

  for (int a = 1; a < argc; a++) {
    const Suite *found = NULL;

    for (size_t i = 0; i < suite_count; i++) {
      if (strcmp(argv[a], suites[i].name) == 0) {
        found = &suites[i];
        break;
      }
    }

    if (found == NULL) {
      printf("unknown suite '%s'; known suites are:", argv[a]);
      for (size_t i = 0; i < suite_count; i++)
        printf(" %s", suites[i].name);
      printf("\n");
      return 2;
    }

    MU_RUN_SUITE(found->run);
  }

  MU_REPORT();
  return MU_EXIT_CODE;
}
