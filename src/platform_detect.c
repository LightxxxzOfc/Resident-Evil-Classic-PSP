#include "platform_detect.h"
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <string.h>

static int detected_mode = HW_MODE_PSP_REAL;

static int check_is_ppsspp(void) {
    SceUID dfd = sceIoDopen("emulator:/");
    if (dfd >= 0) {
        sceIoDclose(dfd);
        return 1;
    }

    SceUID mod_ids[64];
    int count = 0;
    if (sceKernelGetModuleIdList(mod_ids, sizeof(mod_ids), &count) >= 0) {
        SceKernelModuleInfo info;
        for (int i = 0; i < count; i++) {
            memset(&info, 0, sizeof(info));
            info.size = sizeof(info);
            if (sceKernelQueryModuleInfo(mod_ids[i], &info) >= 0) {
                if (strstr(info.name, "PPSSPP") != NULL || strstr(info.name, "ppsspp") != NULL) {
                    return 1;
                }
            }
        }
    }

    SceUID fd = sceIoOpen("host0:/", PSP_O_RDONLY, 0777);
    if (fd >= 0) {
        sceIoClose(fd);
        return 1;
    }

    return 0;
}

int platform_detect_run(int step) {
    if (step == 1) {
        detected_mode = check_is_ppsspp() ? HW_MODE_PPSSPP : HW_MODE_PSP_REAL;
    }
    if (step >= 2) {
        return 1;
    }
    return 0;
}

int platform_get_mode(void) {
    return detected_mode;
}

const char* platform_mode_label(void) {
    return (detected_mode == HW_MODE_PPSSPP)
        ? "AMBIENTE: PPSSPP EMULATOR"
        : "PSP / XMB POPS NATIVO";
}

const char* platform_engine_label(void) {
    return (detected_mode == HW_MODE_PPSSPP)
        ? "MOTOR: PCSX4ALL MIPS + GPU HD LUT"
        : "MOTOR: SONY POPS + PRX HD/TROFEUS";
}
