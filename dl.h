#ifndef DL_H
#define DL_H

#include <stddef.h>
#include <stdlib.h>

#define DL_INITIAL_CAPACITY 15

#define DL(T)                                                                  \
  struct {                                                                     \
    T *values;                                                                 \
    size_t length;                                                             \
    size_t capacity;                                                           \
  }

#define DL_INIT(dl)                                                            \
  do {                                                                         \
    (dl)->values = NULL;                                                       \
    (dl)->length = (dl)->capacity = 0;                                         \
  } while (0)

#define DL_DEINIT(dl)                                                          \
  do {                                                                         \
    if ((dl)->values)                                                          \
      free((dl)->values);                                                      \
  } while (0)

#define DL_APPEND(dl, val)                                                     \
  do {                                                                         \
    if ((dl)->length == (dl)->capacity) {                                      \
      (dl)->capacity =                                                         \
          (dl)->capacity == 0 ? DL_INITIAL_CAPACITY : (dl)->capacity << 1;     \
      (dl)->values =                                                           \
          realloc((dl)->values, sizeof(*(dl)->values) * (dl)->capacity);       \
    }                                                                          \
    (dl)->values[(dl)->length++] = (val);                                      \
  } while (0)
#endif /* DL_H */
