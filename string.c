#include "string.h"

#include <errno.h>
#include <stdlib.h>

#define STRING_INITIAL_CAPACITY 4

void string_init(struct string *s)
{
  s->cstr   = NULL;
  s->length = s->capacity = 0;
}

void string_deinit(struct string *s)
{
  if (s->cstr)
    free(s->cstr);
}

int string_append(struct string *s, char c)
{
  if (s->length == s->capacity) {
    char *newcstr;

    s->capacity = s->capacity == 0 ? STRING_INITIAL_CAPACITY : s->capacity << 1;
    newcstr     = realloc(s->cstr, s->capacity + 1);
    if (newcstr == NULL) {
      return ENOMEM;
    }
    s->cstr = newcstr;
  }

  s->cstr[s->length++] = c;
  s->cstr[s->length]   = '\0';
  return 0;
}

void string_clear(struct string *s)
{
  if (s->cstr != NULL)
    s->cstr[0] = '\0';
  s->length = 0;
}
