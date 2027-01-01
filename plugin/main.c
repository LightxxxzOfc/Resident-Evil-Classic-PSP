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

static uint16_t lut16[65536];
static int lut_ready = 0;

static inline int clamp255(int v) {
    return (v < 0) ? 0 : ((v > 255) ? 255 : v);
}

static void boost_rgb(int r, int g, int b, int* ro, int* go, int* bo) {
    /* +10% Contraste e +10% Brilho */
    r = ((r - 128) * 110) / 100 + 128 + 14;
    g = ((g - 128) * 110) / 100 + 128 + 14;
    b = ((b - 128) * 110) / 100 + 128 + 14;
    r = clamp255(r); g = clamp255(g); b = clamp255(b);
    /* +20% Saturacao via luminancia */
    int luma = (77 * r + 150 * g + 29 * b) >> 8;
    *ro = clamp255(luma + ((r - luma) * 120) / 100);
    *go = clamp255(luma + ((g - luma) * 120) / 100);
    *bo = clamp255(luma + ((b - luma) * 120) / 100);
}

static void init_color_lut(void) {
    if (lut_ready) return;
    for (int i = 0; i < 65536; i++) {
        int r5 = i & 0x1F;
        int g5 = (i >> 5) & 0x1F;
        int b5 = (i >> 10) & 0x1F;
        int a1 = (i >> 15) & 0x01;
        int ro, go, bo;
        boost_rgb((r5 << 3) | (r5 >> 2), (g5 << 3) | (g5 >> 2), (b5 << 3) | (b5 >> 2), &ro, &go, &bo);
        lut16[i] = (uint16_t)((a1 << 15) | ((bo >> 3) << 10) | ((go >> 3) << 5) | (ro >> 3));
    }
    lut_ready = 1;
}

static void apply_color_boost(void) {
    if (!lut_ready) return;
    void* vram = NULL;
    int bw = 512, fmt = 0, sync = 0;
    if (sceDisplayGetFrameBuf(&vram, &bw, &fmt, PSP_DISPLAY_SETBUF_NEXTFRAME) < 0 || !vram) return;

    if (fmt == PSP_DISPLAY_PIXEL_FORMAT_5551) {
        uint16_t* fb = (uint16_t*)((uintptr_t)vram | 0x40000000);
        for (int y = 0; y < 272; y++) {
            uint16_t* row = fb + y * bw;
            for (int x = 0; x < 480; x++) {
                row[x] = lut16[row[x]];
            }
        }
    } else if (fmt == PSP_DISPLAY_PIXEL_FORMAT_8888) {
        uint32_t* fb = (uint32_t*)((uintptr_t)vram | 0x40000000);
        for (int y = 0; y < 272; y++) {
            uint32_t* row = fb + y * bw;
            for (int x = 0; x < 480; x++) {
                uint32_t p = row[x];
                int ro, go, bo;
                boost_rgb(p & 0xFF, (p >> 8) & 0xFF, (p >> 16) & 0xFF, &ro, &go, &bo);
                row[x] = (p & 0xFF000000U) | ((uint32_t)bo << 16) | ((uint32_t)go << 8) | (uint32_t)ro;
            }
        }
    }
}

static const uint8_t MINI_FONT[39][8] = {
    {0x18,0x24,0x42,0x7E,0x42,0x42,0x42,0x00}, /* A */
    {0x7C,0x42,0x42,0x7C,0x42,0x42,0x7C,0x00}, /* B */
    {0x3C,0x42,0x40,0x40,0x40,0x42,0x3C,0x00}, /* C */
    {0x78,0x44,0x42,0x42,0x42,0x44,0x78,0x00}, /* D */
    {0x7E,0x40,0x40,0x78,0x40,0x40,0x7E,0x00}, /* E */
    {0x7E,0x40,0x40,0x78,0x40,0x40,0x40,0x00}, /* F */
    {0x3C,0x42,0x40,0x4E,0x42,0x42,0x3C,0x00}, /* G */
    {0x42,0x42,0x42,0x7E,0x42,0x42,0x42,0x00}, /* H */
    {0x3E,0x08,0x08,0x08,0x08,0x08,0x3E,0x00}, /* I */
    {0x1F,0x04,0x04,0x04,0x44,0x44,0x38,0x00}, /* J */
    {0x42,0x44,0x48,0x70,0x48,0x44,0x42,0x00}, /* K */
    {0x40,0x40,0x40,0x40,0x40,0x40,0x7E,0x00}, /* L */
    {0x42,0x66,0x5A,0x42,0x42,0x42,0x42,0x00}, /* M */
    {0x42,0x62,0x52,0x4A,0x46,0x42,0x42,0x00}, /* N */
    {0x3C,0x42,0x42,0x42,0x42,0x42,0x3C,0x00}, /* O */
    {0x7C,0x42,0x42,0x7C,0x40,0x40,0x40,0x00}, /* P */
    {0x3C,0x42,0x42,0x42,0x4A,0x44,0x3A,0x00}, /* Q */
    {0x7C,0x42,0x42,0x7C,0x48,0x44,0x42,0x00}, /* R */
    {0x3C,0x42,0x40,0x3C,0x02,0x42,0x3C,0x00}, /* S */
    {0x7F,0x08,0x08,0x08,0x08,0x08,0x08,0x00}, /* T */
    {0x42,0x42,0x42,0x42,0x42,0x42,0x3C,0x00}, /* U */
    {0x42,0x42,0x42,0x42,0x24,0x24,0x18,0x00}, /* V */
    {0x42,0x42,0x42,0x42,0x5A,0x66,0x42,0x00}, /* W */
    {0x42,0x24,0x18,0x18,0x18,0x24,0x42,0x00}, /* X */
    {0x41,0x22,0x14,0x08,0x08,0x08,0x08,0x00}, /* Y */
    {0x7E,0x04,0x08,0x10,0x20,0x40,0x7E,0x00}, /* Z */
    {0x3C,0x46,0x4A,0x52,0x62,0x42,0x3C,0x00}, /* 0 */
    {0x08,0x18,0x28,0x08,0x08,0x08,0x3E,0x00}, /* 1 */
    {0x3C,0x42,0x02,0x0C,0x30,0x40,0x7E,0x00}, /* 2 */
    {0x3C,0x42,0x02,0x1C,0x02,0x42,0x3C,0x00}, /* 3 */
    {0x04,0x0C,0x14,0x24,0x7E,0x04,0x04,0x00}, /* 4 */
    {0x7E,0x40,0x7C,0x02,0x02,0x42,0x3C,0x00}, /* 5 */
    {0x1C,0x20,0x40,0x7C,0x42,0x42,0x3C,0x00}, /* 6 */
    {0x7E,0x02,0x04,0x08,0x10,0x10,0x10,0x00}, /* 7 */
    {0x3C,0x42,0x42,0x3C,0x42,0x42,0x3C,0x00}, /* 8 */
    {0x3C,0x42,0x42,0x3E,0x02,0x04,0x38,0x00}, /* 9 */
    {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}, /* : */
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, /* - */
    {0x08,0x08,0x08,0x08,0x08,0x00,0x08,0x00}  /* ! */
};

static int glyph_idx(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + (c - '0');
    if (c == ':') return 36;
    if (c == '-') return 37;
    if (c == '!') return 38;
    return -1;
}

static void fb_put_px(void* vram, int bw, int fmt, int x, int y, uint32_t c32, uint16_t c16) {
    if (fmt == PSP_DISPLAY_PIXEL_FORMAT_8888) {
        ((uint32_t*)((uintptr_t)vram | 0x40000000))[y * bw + x] = c32;
    } else {
        ((uint16_t*)((uintptr_t)vram | 0x40000000))[y * bw + x] = c16;
    }
}

static void fb_draw_str(void* vram, int bw, int fmt, int x, int y, const char* s, int max_c, uint32_t c32, uint16_t c16) {
    for (int i = 0; s[i] && i < max_c; i++) {
        int g = glyph_idx(s[i]);
        if (g >= 0) {
            for (int r = 0; r < 8; r++) {
                uint8_t row = MINI_FONT[g][r];
                for (int col = 0; col < 7; col++) {
                    if (row & (0x80 >> col)) {
                        fb_put_px(vram, bw, fmt, x + i * 7 + col, y + r, c32, c16);
                    }
                }
            }
        }
    }
}

static void draw_popup_overlay(void) {
    if (!pop_t0) return;
    unsigned long long now = (unsigned long long)sceKernelGetSystemTimeWide();
    if (now - pop_t0 > 4500000ULL) { pop_t0 = 0; return; }

    void* vram = NULL;
    int bw = 512, fmt = 0, sync = 0;
    if (sceDisplayGetFrameBuf(&vram, &bw, &fmt, PSP_DISPLAY_SETBUF_NEXTFRAME) < 0 || !vram) return;

    int x0 = 184, y0 = 10, w = 286, h = 38;
    for (int y = y0; y < y0 + h; y++) {
        for (int x = x0; x < x0 + w; x++) {
            int b = (y == y0 || y == y0 + h - 1 || x == x0 || x == x0 + w - 1 || x < x0 + 3);
            fb_put_px(vram, bw, fmt, x, y, b ? 0xFF00CCFF : 0xF014100E, b ? 0x833F : 0x8C65);
        }
    }
    /* Badge dourado RA 24x24 */
    for (int y = y0 + 7; y < y0 + 31; y++) {
        for (int x = x0 + 9; x < x0 + 33; x++) {
            int b = (y < y0 + 9 || y >= y0 + 29 || x < x0 + 11 || x >= x0 + 31);
            int c = (y >= y0 + 14 && y < y0 + 24 && x >= x0 + 16 && x < x0 + 26);
            uint32_t c32 = b ? 0xFF00CCFF : (c ? 0xFF33D7FF : 0xFF282018);
            uint16_t c16 = b ? 0x833F : (c ? 0x9B7F : 0x98A5);
            fb_put_px(vram, bw, fmt, x, y, c32, c16);
        }
    }
    fb_draw_str(vram, bw, fmt, x0 + 40, y0 + 8,  pop_title, 34, 0xFF33D7FF, 0x9B7F);
    fb_draw_str(vram, bw, fmt, x0 + 40, y0 + 21, pop_desc,  34, 0xFFFFFFFF, 0xFFFF);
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
    init_color_lut();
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

        apply_color_boost();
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
