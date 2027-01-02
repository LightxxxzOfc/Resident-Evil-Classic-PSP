#include "platform_detect.h"
#include <pspkernel.h>
#include <pspiofilemgr.h>

static int detected_mode = HW_MODE_PSP_REAL;

int platform_detect_run(int step) {
    if (step >= 2) {
        detected_mode = HW_MODE_PSP_REAL;
        return 1;
    }
    return 0;
}

int platform_get_mode(void) {
    return HW_MODE_PSP_REAL;
}

const char* platform_mode_label(void) {
    return "PSP / XMB POPS NATIVO";
}

const char* platform_engine_label(void) {
    return "MOTOR: SONY POPS + PRX HD/TROFEUS";
}
