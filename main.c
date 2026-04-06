#include <stdbool.h>

#include "michael.h"

int main(void)
{
  struct michael_json *json;

  json = michael_json_parse();
  michael_json_dump(json);

  return 0;
}
