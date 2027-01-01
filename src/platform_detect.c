#include "platform_detect.h"
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <string.h>

static int detected_mode = HW_MODE_UNKNOWN;

int platform_detect_run(int step) {
    if (step == 0) {
        SceUID fd1 = sceIoOpen("force_ppsspp.txt", PSP_O_RDONLY, 0777);
        if (fd1 >= 0) { sceIoClose(fd1); detected_mode = HW_MODE_PPSSPP; return 1; }
        SceUID fd2 = sceIoOpen("force_psp.txt", PSP_O_RDONLY, 0777);
        if (fd2 >= 0) { sceIoClose(fd2); detected_mode = HW_MODE_PSP_REAL; return 1; }
    } else if (step == 1) {
        /* PPSSPP expoe o dispositivo virtual emulator:/ */
        SceUID dfd = sceIoDopen("emulator:/");
        if (dfd >= 0) {
            sceIoDclose(dfd);
            detected_mode = HW_MODE_PPSSPP;
            return 1;
        }
    } else if (step == 2) {
        int out = 0;
        int res = sceIoDevctl("emulator:", 0, NULL, 0, &out, sizeof(out));
        if (res >= 0 || (unsigned int)res != 0x80020321U) {
            detected_mode = HW_MODE_PPSSPP;
        } else {
            detected_mode = HW_MODE_PSP_REAL;
        }
        return 1;
    }
    return 0;
}

int platform_get_mode(void) {
    return (detected_mode == HW_MODE_UNKNOWN) ? HW_MODE_PSP_REAL : detected_mode;
}

const char* platform_mode_label(void) {
    return (platform_get_mode() == HW_MODE_PPSSPP) ? "EMULADOR PPSSPP" : "CONSOLE PSP REAL";
}

const char* platform_engine_label(void) {
    return (platform_get_mode() == HW_MODE_PPSSPP)
        ? "MOTOR: PCSX4ALL + GPU_UNAI (SOFTWARE)"
        : "MOTOR: SONY POPS NATIVO (HARDWARE)";
}
