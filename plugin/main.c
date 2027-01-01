#include <pspkernel.h>
#include <pspdisplay.h>
#include <psprtc.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("RE_Trophies_PRX", PSP_MODULE_KERNEL, 1, 0);
PSP_NO_CREATE_MAIN_THREAD();

#define TROPHY_GAMES 3
#define TROPHY_MAX   16

typedef struct {
    uint16_t year, month, day, hour, minute, second;
    uint16_t unlocked, pad;
} TrophyStamp;

static TrophyStamp stamps[TROPHY_GAMES][TROPHY_MAX];
static volatile int running = 1;
static SceUID thid = -1;

static char pop_title[40];
static char pop_desc[48];
static unsigned long long pop_t0 = 0;

static const char* SAVE_PATHS[2] = {
    "ms0:/PSP/GAME/ResidentEvilCollection/trophies.dat",
    "ef0:/PSP/GAME/ResidentEvilCollection/trophies.dat"
};

static void load_stamps(void) {
    memset(stamps, 0, sizeof(stamps));
    for (int i = 0; i < 2; i++) {
        SceUID fd = sceIoOpen(SAVE_PATHS[i], PSP_O_RDONLY, 0777);
        if (fd >= 0) {
            sceIoRead(fd, stamps, sizeof(stamps));
            sceIoClose(fd);
            return;
        }
    }
}

static void save_stamps(void) {
    for (int i = 0; i < 2; i++) {
        SceUID fd = sceIoOpen(SAVE_PATHS[i], PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
        if (fd >= 0) {
            sceIoWrite(fd, stamps, sizeof(stamps));
            sceIoClose(fd);
            return;
        }
    }
}

static void unlock_trophy(int game, int idx, const char* title, const char* desc) {
    if (game < 0 || game >= TROPHY_GAMES || idx < 0 || idx >= TROPHY_MAX) return;
    if (stamps[game][idx].unlocked) return;

    pspTime tm;
    if (sceRtcGetCurrentClockLocalTime(&tm) >= 0) {
        stamps[game][idx].year   = tm.year;
        stamps[game][idx].month  = tm.month;
        stamps[game][idx].day    = tm.day;
        stamps[game][idx].hour   = tm.hour;
        stamps[game][idx].minute = tm.minutes;
        stamps[game][idx].second = tm.seconds;
    }
    stamps[game][idx].unlocked = 1;
    save_stamps();

    snprintf(pop_title, sizeof(pop_title), "TROFEU: %s", title);
    snprintf(pop_desc, sizeof(pop_desc), "%s", desc);
    pop_t0 = (unsigned long long)sceKernelGetSystemTimeWide();
}

/* Desenha barra de notificacao direta no framebuffer do PSP durante o POPS */
static void draw_popup_overlay(void) {
    if (!pop_t0) return;
    unsigned long long now = (unsigned long long)sceKernelGetSystemTimeWide();
    if (now - pop_t0 > 4000000ULL) { pop_t0 = 0; return; }

    void* vram = NULL;
    int bufferwidth = 512, pixelformat = 0, sync = 0;
    if (sceDisplayGetFrameBuf(&vram, &bufferwidth, &pixelformat, &sync) < 0 || !vram) return;

    int x0 = 190, y0 = 10, w = 280, h = 34;
    if (pixelformat == PSP_DISPLAY_PIXEL_FORMAT_8888) {
        uint32_t* fb = (uint32_t*)((uintptr_t)vram | 0x40000000);
        for (int y = y0; y < y0 + h; y++) {
            for (int x = x0; x < x0 + w; x++) {
                int border = (y == y0 || y == y0 + h - 1 || x == x0 || x == x0 + w - 1 || x < x0 + 4);
                fb[y * bufferwidth + x] = border ? 0xFF2222EE : 0xEE100608;
            }
        }
    } else {
        uint16_t* fb = (uint16_t*)((uintptr_t)vram | 0x40000000);
        for (int y = y0; y < y0 + h; y++) {
            for (int x = x0; x < x0 + w; x++) {
                int border = (y == y0 || y == y0 + h - 1 || x == x0 || x == x0 + w - 1 || x < x0 + 4);
                fb[y * bufferwidth + x] = border ? 0x801F : 0x8402;
            }
        }
    }
}

/* Procura assinatura do disco PS1 na RAM do POPS (0x09000000..0x09200000) */
static int detect_ps1_game(uintptr_t* ps1_ram_base) {
    uintptr_t base = 0x09000000;
    const uint8_t* mem = (const uint8_t*)base;
    for (size_t off = 0; off < 0x10000; off += 4) {
        if (mem[off] == 'S' && mem[off+1] == 'L' && mem[off+2] == 'U' && mem[off+3] == 'S') {
            *ps1_ram_base = base;
            if (!memcmp(mem + off, "SLUS_001.70", 11) || !memcmp(mem + off, "SLUS_007.47", 11)) return 0; /* RE1 */
            if (!memcmp(mem + off, "SLUS_004.21", 11) || !memcmp(mem + off, "SLUS_005.92", 11) ||
                !memcmp(mem + off, "SLUS_007.48", 11) || !memcmp(mem + off, "SLUS_007.56", 11)) return 1; /* RE2 */
            if (!memcmp(mem + off, "SLUS_009.23", 11)) return 2; /* RE3 */
        }
    }
    return -1;
}

static int monitor_thread(SceSize args, void* argp) {
    (void)args; (void)argp;
    sceKernelDelayThread(4000000); /* Aguarda POPS inicializar */
    load_stamps();

    int game = -1;
    uintptr_t ram = 0;

    while (running) {
        if (game < 0) {
            game = detect_ps1_game(&ram);
            if (game < 0) {
                sceKernelDelayThread(1000000);
                continue;
            }
        }

        /* Monitoramento em tempo real da RAM do PS1 */
        const uint8_t* psx = (const uint8_t*)ram;
        if (game == 0) {
            /* RE1 (Director's Cut / Original): HP > 0 e sala ativa -> Bem-vindo a Raccoon */
            uint16_t hp = *(const uint16_t*)(psx + 0x0C51AC);
            uint8_t room = psx[0x0C8678];
            if (hp > 0 && hp <= 200) {
                unlock_trophy(0, 0, "Bem-vindo a Raccoon", "Inicie sua jornada na Mansao Spencer.");
            }
            if (room == 0x17 || room == 0x18) {
                unlock_trophy(0, 6, "Laboratorio Subterraneo", "Acesse o laboratorio secreto.");
            }
        } else if (game == 1) {
            /* RE2 (DualShock / Original): HP > 0 e sala RPD */
            uint16_t hp = *(const uint16_t*)(psx + 0x0D65FE);
            uint8_t stage = psx[0x0D78C0];
            uint8_t room  = psx[0x0D78C1];
            if (hp > 0 && hp <= 200) {
                unlock_trophy(1, 0, "Noite de Pesadelo", "Chegue a delegacia da R.P.D. com vida.");
            }
            if (stage == 1 && (room == 0x0E || room == 0x14)) {
                unlock_trophy(1, 1, "Delegacia Sitiada", "Encontre a sala segura da R.P.D.");
            }
            if (stage == 3) {
                unlock_trophy(1, 4, "Esgotos de Raccoon", "Alcance os esgotos subterraneos.");
            }
            if (stage == 5) {
                unlock_trophy(1, 5, "Laboratorio NEST", "Chegue ao complexo subterraneo.");
            }
        } else if (game == 2) {
            /* RE3: Nemesis */
            uint16_t hp = *(const uint16_t*)(psx + 0x0CC27E);
            uint8_t stage = psx[0x0CE384];
            if (hp > 0 && hp <= 200) {
                unlock_trophy(2, 0, "S.T.A.R.S.!", "Sobreviva ao inicio em Raccoon City.");
            }
            if (stage == 3) {
                unlock_trophy(2, 3, "Torre do Relogio", "Chegue a Torre Saint Michael.");
            }
            if (stage == 5) {
                unlock_trophy(2, 5, "Parque de Raccoon", "Atravesse o parque da cidade.");
            }
        }

        draw_popup_overlay();
        sceDisplayWaitVblankStart();
    }
    return 0;
}

int module_start(SceSize args, void* argp) {
    (void)args; (void)argp;
    thid = sceKernelCreateThread("re_trophies_mon", monitor_thread, 0x18, 0x2000, 0, NULL);
    if (thid >= 0) sceKernelStartThread(thid, 0, NULL);
    return 0;
}

int module_stop(SceSize args, void* argp) {
    (void)args; (void)argp;
    running = 0;
    if (thid >= 0) sceKernelWaitThreadEnd(thid, NULL);
    return 0;
}
