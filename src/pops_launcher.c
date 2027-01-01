#include "pops_launcher.h"
#include "menu_bgm.h"
#include "hal_video.h"
#include <pspkernel.h>
#include <pspsdk.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

struct SceKernelLoadExecVSHParam {
    SceSize size;
    SceSize args;
    void *argp;
    const char *key;
    u32 vshmain_args_size;
    void *vshmain_args;
    char *configfile;
    u32 unk4;
    u32 unk5;
};

int vshKernelLoadExecVSHMs2(const char *file, struct SceKernelLoadExecVSHParam *param);
int vshKernelLoadExecVSHMs4(const char *file, struct SceKernelLoadExecVSHParam *param);

static const char* REL_PATHS[4] = {
    "games/RE1/EBOOT.PBP",
    "games/RE2_LEON/EBOOT.PBP",
    "games/RE2_CLAIRE/EBOOT.PBP",
    "games/RE3/EBOOT.PBP"
};

int pops_launch_game(int game_slot, char* status_msg, size_t msg_size) {
    if (game_slot < 0 || game_slot > 3) return -1;

    char cwd[192] = {0};
    if (!getcwd(cwd, sizeof(cwd))) strcpy(cwd, "ms0:/PSP/GAME/ResidentEvilCollection");

    const char* roots[3] = {
        cwd,
        "ms0:/PSP/GAME/ResidentEvilCollection",
        "ef0:/PSP/GAME/ResidentEvilCollection"
    };

    char full_path[256] = {0};
    int found = 0;

    for (int i = 0; i < 3; i++) {
        snprintf(full_path, sizeof(full_path), "%s/%s", roots[i], REL_PATHS[game_slot]);
        SceUID fd = sceIoOpen(full_path, PSP_O_RDONLY, 0777);
        if (fd >= 0) {
            sceIoClose(fd);
            found = 1;
            break;
        }
    }

    if (!found) {
        if (status_msg && msg_size > 0) {
            snprintf(status_msg, msg_size, "Falta: %s", REL_PATHS[game_slot]);
        }
        return -1;
    }

    menu_bgm_stop();
    hal_video_shutdown();

    struct SceKernelLoadExecVSHParam param;
    memset(&param, 0, sizeof(param));
    param.size = sizeof(param);
    param.args = strlen(full_path) + 1;
    param.argp = (void*)full_path;
    param.key = "pops";

    int ret = -1;
    if (strncmp(full_path, "ef0:", 4) == 0) {
        ret = vshKernelLoadExecVSHMs4(full_path, &param);
    } else {
        ret = vshKernelLoadExecVSHMs2(full_path, &param);
    }

    /* Fallback para PPSSPP caso VSH Bridge retorne erro */
    if (ret < 0) {
        ret = sceKernelLoadExec(full_path, (struct SceKernelLoadExecParam*)&param);
    }

    /* Se ainda falhar, restaura a tela e mostra o codigo exato */
    hal_video_init();
    if (status_msg && msg_size > 0) {
        snprintf(status_msg, msg_size, "Falha POPS: 0x%08X", (unsigned int)ret);
    }
    return ret;
}
