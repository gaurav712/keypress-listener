#ifndef CONFIG_H
#define CONFIG_H

#include <libinput.h>

/* Keyboard key handlers - add your key mappings here */
typedef struct {
  uint32_t key_code;
  char command[256];
} key_handler_t;

/* Define your key handlers here - add/remove as needed */
static const key_handler_t key_handlers[] = {
  {113, "pactl set-sink-mute @DEFAULT_SINK@ toggle"},
  {114, "pactl set-sink-volume @DEFAULT_SINK@ -10%"},
  {115, "pactl set-sink-volume @DEFAULT_SINK@ +10%"},
  {248, "pactl set-source-mute @DEFAULT_SOURCE@ toggle"},
  {224, "sudo brightnessctl set 5%-"},
  {225, "sudo brightnessctl set +5%"},
};

/* Get the number of handlers dynamically */
#define KEY_HANDLERS_COUNT (sizeof(key_handlers) / sizeof(key_handlers[0]))

/* Function to find handler for a key press */
const key_handler_t* find_key_handler(uint32_t key_code);

#endif /* CONFIG_H */
