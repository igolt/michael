#include "michael.h"
#include "string.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
  TOK_LBRACE,   // {
  TOK_RBRACE,   // }
  TOK_LBRACKET, // [
  TOK_RBRACKET, // ]
  TOK_COMMA,    // ,
  TOK_COLON,    // :
  TOK_STRING,   // "foo"
  TOK_FALSE,    // false
  TOK_TRUE,     // true
  TOK_NULL,     // null
  TOK_EOF = -1  // EOF
} michael__token_kind_t;

#define TOK_MAP(XX)                                                            \
  XX(TOK_LBRACE)                                                               \
  XX(TOK_RBRACE)                                                               \
  XX(TOK_LBRACKET)                                                             \
  XX(TOK_RBRACKET)                                                             \
  XX(TOK_COMMA)                                                                \
  XX(TOK_COLON)                                                                \
  XX(TOK_STRING)                                                               \
  XX(TOK_FALSE)                                                                \
  XX(TOK_TRUE)                                                                 \
  XX(TOK_NULL)                                                                 \
  XX(TOK_EOF)

typedef struct michael__token {
  michael__token_kind_t kind;
  struct string lexeme;
} michael__token_t;

static const char *token_kind_str(michael__token_kind_t kind)
{
  switch (kind) {
#define XX(_kind)                                                              \
  case _kind:                                                                  \
    return #_kind;
    TOK_MAP(XX)
#undef XX
    default:
      return "invalid token";
  }
}

typedef enum {
  FALSE_F,
  FALSE_A,
  FALSE_L,
  FALSE_S,
  TRUE_T,
  TRUE_R,
  TRUE_U,
  NULL_N,
  NULL_U,
  NULL_L,
} michael__sm_state;

#define _STATE_CASE(_state, _c, _action)                                       \
  case _state: {                                                               \
    c = getchar();                                                             \
    if (c != _c) {                                                             \
      fprintf(stderr, "expected '%c' but got '%c' (%d)\n", _c, (char)c, c);    \
      exit(1);                                                                 \
    }                                                                          \
                                                                               \
    string_append(&token->lexeme, c);                                          \
    do                                                                         \
      _action while (0);                                                       \
  } break

#define STATE_CASE(_state, _c, _next_state)                                    \
  _STATE_CASE(_state, _c, { state = _next_state; })

#define FINAL_STATE_CASE(_state, _c, _kind)                                    \
  _STATE_CASE(_state, _c, {                                                    \
    token->kind = _kind;                                                       \
    return;                                                                    \
  })

#define SINGLE_CHAR_TOK_CASE(_c, _kind)                                        \
  case _c: {                                                                   \
    token->kind = _kind;                                                       \
    return;                                                                    \
  } break

#define STATE_SEQ_FIRST_CHAR_CASE(_c, _state)                                  \
  case _c: {                                                                   \
    state = _state;                                                            \
  } break

static void next_token(michael__token_t *token)
{
  int c;
  michael__sm_state state;

  string_clear(&token->lexeme);
  while (isspace(c = getchar()))
    continue;

  switch (c) {
    SINGLE_CHAR_TOK_CASE(',', TOK_COMMA);
    SINGLE_CHAR_TOK_CASE(':', TOK_COLON);
    SINGLE_CHAR_TOK_CASE('{', TOK_LBRACE);
    SINGLE_CHAR_TOK_CASE('}', TOK_RBRACE);
    SINGLE_CHAR_TOK_CASE('[', TOK_LBRACKET);
    SINGLE_CHAR_TOK_CASE(']', TOK_RBRACKET);
    SINGLE_CHAR_TOK_CASE(EOF, TOK_EOF);

    STATE_SEQ_FIRST_CHAR_CASE('f', FALSE_F);
    STATE_SEQ_FIRST_CHAR_CASE('t', TRUE_T);
    STATE_SEQ_FIRST_CHAR_CASE('n', NULL_N);

    case '"':
      string_append(&token->lexeme, c);
      while ((c = getchar()) != EOF && c != '"') {
        string_append(&token->lexeme, c);
      }

      if (c == EOF) {
        fprintf(stderr, "unterminated string\n");
        exit(1);
      }
      string_append(&token->lexeme, c);
      token->kind = TOK_STRING;
      return;
      break;

    default:
      fprintf(stderr, "unexpected character '%c' (%d)\n", (char)c, c);
      exit(1);
  }

  string_append(&token->lexeme, c);

  for (;;) {
    switch (state) {
      STATE_CASE(FALSE_F, 'a', FALSE_A);
      STATE_CASE(FALSE_A, 'l', FALSE_L);
      STATE_CASE(FALSE_L, 's', FALSE_S);
      FINAL_STATE_CASE(FALSE_S, 'e', TOK_FALSE);

      STATE_CASE(TRUE_T, 'r', TRUE_R);
      STATE_CASE(TRUE_R, 'u', TRUE_U);
      FINAL_STATE_CASE(TRUE_U, 'e', TOK_TRUE);

      STATE_CASE(NULL_N, 'u', NULL_U);
      STATE_CASE(NULL_U, 'l', NULL_L);
      FINAL_STATE_CASE(NULL_L, 'l', TOK_NULL);
    }
  }
}

static struct michael_json *michael_json__new_literal(michael_json_type_t type)
{
  struct michael_json *json = malloc(sizeof(*json));

  if (json == NULL)
    return NULL;
  json->type = type;
  return json;
}

#define michael_json__new_null()  michael_json__new_literal(MICHAEL_JSON_NULL)
#define michael_json__new_true()  michael_json__new_literal(MICHAEL_JSON_TRUE)
#define michael_json__new_false() michael_json__new_literal(MICHAEL_JSON_FALSE)

static struct michael_json *michael_json__new_string(struct string *lexeme)
{
  struct michael_json_string *json = malloc(sizeof(*json));

  json->type  = MICHAEL_JSON_STRING;
  json->value = strndup(lexeme->cstr + 1, lexeme->length - 2);

  return (struct michael_json *)json;
}

/* Forward declarations */
static struct michael_json *parse_array(michael__token_t *token);
static struct michael_json *parse_object(michael__token_t *token);

struct michael_json *parse_value(michael__token_t *token)
{

  switch (token->kind) {
    case TOK_NULL:
      return michael_json__new_null();

    case TOK_TRUE:
      return michael_json__new_true();

    case TOK_FALSE:
      return michael_json__new_false();

    case TOK_STRING:
      return michael_json__new_string(&token->lexeme);

    case TOK_LBRACKET:
      return parse_array(token);

    case TOK_LBRACE:
      return parse_object(token);

    default:
      fprintf(stderr, "unexpected token: %s\n", token_kind_str(token->kind));
      exit(1);
  }
}

static struct michael_json *parse_array(michael__token_t *token)
{
  struct michael_json *json;
  struct michael_json_array *arr;

  arr = malloc(sizeof *arr);

  arr->type = MICHAEL_JSON_ARRAY;
  DL_INIT(&arr->value);

  next_token(token);
  if (token->kind == TOK_RBRACKET) {
    return (struct michael_json *)arr;
  }

  for (;;) {
    json = parse_value(token);
    DL_APPEND(&arr->value, json);
    next_token(token);

    if (token->kind == TOK_RBRACKET) {
      break;
    }

    if (token->kind != TOK_COMMA) {
      fprintf(stderr, "expected ',' or ']' after array element");
      exit(1);
    }
    next_token(token);
  }
  return (struct michael_json *)arr;
}

/* Forward declaration */
static void michael_json_object__set(struct michael_json_object *obj, char *key,
                                     struct michael_json *value);

static struct michael_json *parse_object(michael__token_t *token)
{
  char *key;
  struct michael_json *value;
  struct michael_json_object *obj;

  obj = malloc(sizeof(*obj));

  obj->type = MICHAEL_JSON_OBJECT;

  next_token(token);
  if (token->kind == TOK_RBRACE) {
    return (struct michael_json *)obj;
  }

  if (token->kind != TOK_STRING) {
    fprintf(stderr, "expected double-quoted object property name or '}'\n");
    exit(1);
  }

  for (;;) {
    key = strndup(token->lexeme.cstr + 1, token->lexeme.length - 2);

    next_token(token);
    if (token->kind != TOK_COLON) {
      fprintf(stderr,
              "expected ':' after object property name but got: %s(%s)\n",
              token_kind_str(token->kind), token->lexeme.cstr);
      exit(1);
    }

    next_token(token);
    value = parse_value(token);

    michael_json_object__set(obj, key, value);

    next_token(token);
    if (token->kind == TOK_RBRACE) {
      break;
    }

    if (token->kind != TOK_COMMA) {
      fprintf(stderr,
              "expected ',' or '}' after object property value in JSON but got "
              "%s(%s)\n",
              token_kind_str(token->kind), token->lexeme.cstr);
      exit(1);
    }

    next_token(token);
    if (token->kind != TOK_STRING) {
      fprintf(stderr, "expected double-quoted object property name\n");
      exit(1);
    }
  }
  return (struct michael_json *)obj;
}

static long hash_key(const char *key)
{
  long hash = 0;

  for (; *key; key++) {
    hash = (hash * 64 + *key) % MICHAEL_JSON_OBJECT__ENTRIES_SIZE;
  }
  return hash;
}

static void michael_json_object__set(struct michael_json_object *obj, char *key,
                                     struct michael_json *value)
{
  long key_hash                            = hash_key(key);
  struct michael_json_object__entry *entry = malloc(sizeof(*entry));

  entry->key   = key;
  entry->value = value;
  entry->next  = obj->value.entries[key_hash];

  obj->value.entries[key_hash] = entry;
}

static void json_dump(struct michael_json *json)
{
  switch (json->type) {
    case MICHAEL_JSON_NULL:
      printf("null");
      break;

    case MICHAEL_JSON_TRUE:
      printf("true");
      break;

    case MICHAEL_JSON_FALSE:
      printf("false");
      break;

    case MICHAEL_JSON_INT:
      printf("MICHAEL_JSON_INT not implemented yet");
      break;

    case MICHAEL_JSON_DOUBLE:
      printf("MICHAEL_JSON_DOUBLE not implemented yet");
      break;

    case MICHAEL_JSON_STRING:
      printf("\"%s\"", ((struct michael_json_string *)json)->value);
      break;

    case MICHAEL_JSON_ARRAY: {
      struct michael_json_array *arr = (struct michael_json_array *)json;

      printf("[");
      for (size_t i = 0; i < arr->value.length; i++) {
        json_dump(arr->value.values[i]);
        if (i == arr->value.length - 1) {
          break;
        }
        printf(", ");
      }
      printf("]");
    } break;

    case MICHAEL_JSON_OBJECT: {
      struct michael_json_object *obj = (struct michael_json_object *)json;
      bool first                      = true;

      printf("{");
      for (size_t i = 0; i < MICHAEL_JSON_OBJECT__ENTRIES_SIZE; i++) {
        struct michael_json_object__entry *entry;

        for (entry = obj->value.entries[i]; entry != NULL;
             entry = entry->next) {
          if (!first) {
            printf(", ");
          } else {
            first = false;
          }
          printf("\"%s\": ", entry->key);
          json_dump(entry->value);
        }
      }
      printf("}");
    } break;
  }
}

/******************************************************************************/
/***************************** PUBLIC API *************************************/
/******************************************************************************/

struct michael_json *michael_json_parse(void)
{
  struct michael_json *json;
  michael__token_t token;

  string_init(&token.lexeme);

  next_token(&token);
  json = parse_value(&token);

  next_token(&token);
  if (token.kind != TOK_EOF) {
    fprintf(stderr, "expected EOF after JSON value\n");
    exit(1);
  }

  string_deinit(&token.lexeme);

  return json;
}

void michael_json_dump(struct michael_json *json)
{
  json_dump(json);
  putchar('\n');
}
