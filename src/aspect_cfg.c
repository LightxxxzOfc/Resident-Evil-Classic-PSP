#include "aspect_cfg.h"
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdint.h>

#define SAVE_DIR   "ms0:/PSP/SAVEDATA/RECOL0001"
#define SAVE_FILE  "ms0:/PSP/SAVEDATA/RECOL0001/CONFIG.BIN"
#define SAVE_MAGIC 0x52454331U

typedef struct { uint32_t magic; int32_t aspect_mode; } ReColSaveData;
static int current_aspect = ASPECT_16_9;
static int config_locked  = 0;

void aspect_cfg_load(void) {
    SceUID fd = sceIoOpen(SAVE_FILE, PSP_O_RDONLY, 0777);
    if (fd >= 0) {
        ReColSaveData data;
        int rd = sceIoRead(fd, &data, sizeof(data));
        sceIoClose(fd);
        if (rd == (int)sizeof(data) && data.magic == SAVE_MAGIC)
            current_aspect = (data.aspect_mode == ASPECT_4_3) ? ASPECT_4_3 : ASPECT_16_9;
    }
}

void aspect_cfg_save(void) {
    sceIoMkdir("ms0:/PSP", 0777);
    sceIoMkdir("ms0:/PSP/SAVEDATA", 0777);
    sceIoMkdir(SAVE_DIR, 0777);
    ReColSaveData data = { SAVE_MAGIC, current_aspect };
    SceUID fd = sceIoOpen(SAVE_FILE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
    if (fd >= 0) { sceIoWrite(fd, &data, sizeof(data)); sceIoClose(fd); }
}

int aspect_cfg_get(void) { return current_aspect; }
void aspect_cfg_toggle(void) {
    if (config_locked) return;
    current_aspect = (current_aspect == ASPECT_16_9) ? ASPECT_4_3 : ASPECT_16_9;
    aspect_cfg_save();
}
void aspect_cfg_set_locked(int locked) { config_locked = locked ? 1 : 0; }
int aspect_cfg_is_locked(void) { return config_locked; }
const char* aspect_cfg_label(void) { return (current_aspect == ASPECT_4_3) ? "4:3" : "16:9"; }
