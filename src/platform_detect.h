#ifndef PLATFORM_DETECT_H
#define PLATFORM_DETECT_H

enum {
    HW_MODE_UNKNOWN = 0,
    HW_MODE_PSP_REAL,
    HW_MODE_PPSSPP
};

int  platform_detect_run(int step);
int  platform_get_mode(void);
const char* platform_mode_label(void);
const char* platform_engine_label(void);

#endif
