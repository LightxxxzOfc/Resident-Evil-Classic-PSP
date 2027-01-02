#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/resource.h>

char cheatsdir[PATH_MAX] = "ms0:/PSP/GAME/ResidentEvilClassic/cheats";
static char mcd1_path[PATH_MAX] = "ms0:/PSP/GAME/ResidentEvilClassic/memcards/mcd001.mcr";
static char mcd2_path[PATH_MAX] = "ms0:/PSP/GAME/ResidentEvilClassic/memcards/mcd002.mcr";

char *GetMemcardPath(int slot) {
    mkdir("ms0:/PSP/GAME/ResidentEvilClassic/memcards", 0777);
    return (slot == 2) ? mcd2_path : mcd1_path;
}

void update_window_size(int w, int h, bool ntsc_fix) {
    (void)w;
    (void)h;
    (void)ntsc_fix;
}

extern "C" int getrusage(int who, struct rusage *usage) {
    (void)who;
    if (usage) memset(usage, 0, sizeof(*usage));
    return -1;
}
