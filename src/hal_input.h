#ifndef HAL_INPUT_H
#define HAL_INPUT_H

#include <stdint.h>

#define GBA_KEY_A      (1 << 0)
#define GBA_KEY_B      (1 << 1)
#define GBA_KEY_SELECT (1 << 2)
#define GBA_KEY_START  (1 << 3)
#define GBA_KEY_RIGHT  (1 << 4)
#define GBA_KEY_LEFT   (1 << 5)
#define GBA_KEY_UP     (1 << 6)
#define GBA_KEY_DOWN   (1 << 7)
#define GBA_KEY_R      (1 << 8)
#define GBA_KEY_L      (1 << 9)

#define PSP_EXTRA_MENU     (1 << 10)
#define PSP_EXTRA_QUICK_R  (1 << 11)

void hal_input_init(void);
uint16_t hal_input_poll(void);
uint16_t hal_input_just_pressed(void);

#endif
