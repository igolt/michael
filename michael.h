#ifndef MICHAEL_H
#define MICHAEL_H

#include <stddef.h>

#include "dl.h"

typedef enum {
  MICHAEL_JSON_TRUE,
  MICHAEL_JSON_FALSE,
  MICHAEL_JSON_NULL,
  MICHAEL_JSON_STRING,
  MICHAEL_JSON_INT,
  MICHAEL_JSON_DOUBLE,
  MICHAEL_JSON_ARRAY,
  MICHAEL_JSON_OBJECT,
} michael_json_type_t;

#define MICHAEL_JSON_FIELDS michael_json_type_t type

struct michael_json {
  MICHAEL_JSON_FIELDS;
};

struct michael_json_int {
  MICHAEL_JSON_FIELDS;
  int value;
};

struct michael_json_double {
  MICHAEL_JSON_FIELDS;
  double value;
};

struct michael_json_string {
  MICHAEL_JSON_FIELDS;
  char *value;
};

struct michael_json_array {
  MICHAEL_JSON_FIELDS;
  DL(struct michael_json *) value;
};

struct michael_json_object__entry {
  char *key;
  struct michael_json *value;
  struct michael_json_object__entry *next;
};

#define MICHAEL_JSON_OBJECT__ENTRIES_SIZE 101

struct michael_json_object {
  MICHAEL_JSON_FIELDS;
  struct {
    struct michael_json_object__entry
        *entries[MICHAEL_JSON_OBJECT__ENTRIES_SIZE];
  } value;
};

struct michael_json *michael_json_parse(void);
void michael_json_dump(struct michael_json *json);

void michael_json_free(struct michael_json *json);

#endif /* MICHAEL_H */
