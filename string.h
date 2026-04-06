#ifndef STRING_H
#define STRING_H

#include <stddef.h>
#include <string.h>

struct string {
  char *cstr;
  size_t length;
  size_t capacity;
};

void string_init(struct string *s);
void string_deinit(struct string *s);

void string_clear(struct string *s);
int string_append(struct string *s, char c);

#endif /* STRING_H */
