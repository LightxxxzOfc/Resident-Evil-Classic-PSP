#include "hal_input.h"
#include <pspctrl.h>

static uint16_t prev_keys = 0;
static uint16_t curr_keys = 0;

void hal_input_init(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
}

uint16_t hal_input_poll(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);

    prev_keys = curr_keys;
    curr_keys = 0;

    if (pad.Buttons & PSP_CTRL_CROSS)    curr_keys |= GBA_KEY_A;
    if (pad.Buttons & PSP_CTRL_CIRCLE)   curr_keys |= GBA_KEY_B;
    if (pad.Buttons & PSP_CTRL_SELECT)   curr_keys |= GBA_KEY_SELECT;
    if (pad.Buttons & PSP_CTRL_START)    curr_keys |= GBA_KEY_START;
    if (pad.Buttons & PSP_CTRL_RIGHT)    curr_keys |= GBA_KEY_RIGHT;
    if (pad.Buttons & PSP_CTRL_LEFT)     curr_keys |= GBA_KEY_LEFT;
    if (pad.Buttons & PSP_CTRL_UP)       curr_keys |= GBA_KEY_UP;
    if (pad.Buttons & PSP_CTRL_DOWN)     curr_keys |= GBA_KEY_DOWN;
    if (pad.Buttons & PSP_CTRL_RTRIGGER) curr_keys |= GBA_KEY_R;
    if (pad.Buttons & PSP_CTRL_LTRIGGER) curr_keys |= GBA_KEY_L;

    if (pad.Lx < 64)  curr_keys |= GBA_KEY_LEFT;
    if (pad.Lx > 192) curr_keys |= GBA_KEY_RIGHT;
    if (pad.Ly < 64)  curr_keys |= GBA_KEY_UP;
    if (pad.Ly > 192) curr_keys |= GBA_KEY_DOWN;

    if (pad.Buttons & PSP_CTRL_TRIANGLE) curr_keys |= PSP_EXTRA_MENU;
    if (pad.Buttons & PSP_CTRL_SQUARE)   curr_keys |= PSP_EXTRA_QUICK_R;

    return curr_keys;
}

uint16_t hal_input_just_pressed(void) {
    return curr_keys & (~prev_keys);
}
