#ifndef RUNTIME_H
#define RUNTIME_H

#include <stdint.h>

/*
  TO HANDLE STRINGS
*/
typedef struct { const char *data; int64_t len; } String;

int32_t __str_eq(const char *a, int64_t alen, const char *b, int64_t blen);
int32_t __str_cmp(const char *a, int64_t alen, const char *b, int64_t blen);
String __str_concat(const char *a, int64_t alen, const char *b, int64_t blen);

typedef struct {
  int32_t *data;
  int64_t len;
  int64_t cap;
} Slice;


#endif
