
/*
This is helper functions for the runtime
*/
  
#include "./runtime.h"

#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <stdio.h>

void append(Slice *slice, int32_t value) {
    if (slice->len < slice->cap) {
        slice->data[slice->len] = value;
        slice->len++;
    } else {
      // TODO add reallocation here
      fprintf(stderr, "panic: can't append to slice because len is over cap\n");
      exit(1);
    }
}

int32_t __str_eq(const char *a, int64_t alen, const char *b, int64_t blen) {
  return alen == blen && memcmp(a, b, alen) == 0;
}

int32_t __str_cmp(const char *a, int64_t alen, const char *b, int64_t blen) {
  int64_t n = alen < blen ? alen : blen;
  int c = memcmp(a, b, n);
  if (c != 0) return c;
  return (alen > blen) - (alen < blen);
}

String __str_concat(const char *a, int64_t alen, const char *b, int64_t blen) {
  char *buf = malloc(alen + blen + 1);
  memcpy(buf, a, alen);
  memcpy(buf + alen, b, blen);
  buf[alen + blen] = '\0';   // keeps printf("%s") working
  return (String){ buf, alen + blen };
}
