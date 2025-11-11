#include "config.h"

#include <stdio.h>
#include <stddef.h>

/* Find handler for a specific key code */
const key_handler_t* find_key_handler(uint32_t key_code) {
  for (size_t i = 0; i < KEY_HANDLERS_COUNT; i++) {
    if (key_handlers[i].key_code == key_code) {
      return &key_handlers[i];
    }
  }
  return NULL;
}
