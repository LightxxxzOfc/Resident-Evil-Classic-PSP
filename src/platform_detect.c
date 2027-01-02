#include "platform_detect.h"
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <systemctrl.h>
#include <string.h>

static int detected_mode = HW_MODE_PPSSPP;

static int check_is_real_psp_cfw(void) {
    /* 1. Se o dispositivo virtual emulator:/ existir, eh 100% PPSSPP */
    SceUID dfd = sceIoDopen("emulator:/");
    if (dfd >= 0) {
        sceIoDclose(dfd);
        return 0;
    }

    /* 2. No PSP real com CFW (PRO / ARK-4 / ME), o modulo SystemControl esta ativo */
    SceUID mod_ids[64];
    int count = 0;
    if (sceKernelGetModuleIdList(mod_ids, sizeof(mod_ids), &count) >= 0) {
        SceKernelModuleInfo info;
        for (int i = 0; i < count; i++) {
            memset(&info, 0, sizeof(info));
            info.size = sizeof(info);
            if (sceKernelQueryModuleInfo(mod_ids[i], &info) >= 0) {
                if (strstr(info.name, "SystemControl") != NULL ||
                    strstr(info.name, "ARK") != NULL ||
                    strstr(info.name, "PRO") != NULL) {
                    return 1;
                }
            }
        }
    }

    return 0;
}

int platform_detect_run(int step) {
    if (step == 1) {
        detected_mode = check_is_real_psp_cfw() ? HW_MODE_PSP_REAL : HW_MODE_PPSSPP;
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
