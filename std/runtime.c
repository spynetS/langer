
/*
This is helper functions for the runtime
*/
  
#include "./runtime.h"

#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <stdio.h>

// usigned int?
int64_t __slice_len(Slice *slice) {
  return slice->len;
}

void *slice_pop(Slice *slice) {
    if (slice->len == 0) {
        return NULL;
    }

    void *value = malloc(slice->element_size);

    if (value == NULL) {
        return NULL;
    }

    memcpy(
        value,
        (char *)slice->data + (slice->len - 1) * slice->element_size,
        slice->element_size
    );

    slice->len--;

    return value;
}

void __slice_del(Slice *slice) {
  slice->cap = 0;
  slice->len = 0;
  assert(slice->data != NULL);
  if(slice->data != NULL)
    free(slice->data);
  slice->data = NULL;
}
void append(Slice *slice, const void *value) {
    if (slice->len >= slice->cap) {
        slice->cap = slice->cap == 0 ? 8 : slice->cap * 2;
        slice->data = realloc(
            slice->data,
            slice->cap * slice->element_size
        );
    }

    memcpy(
        (char *)slice->data + slice->len * slice->element_size,
        value,
        slice->element_size
    );

    slice->len++;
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
