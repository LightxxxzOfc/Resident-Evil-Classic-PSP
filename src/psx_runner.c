#include "psx_runner.h"
#include "hal_video.h"
#include "hal_input.h"
#include "menu_bgm.h"
#include "trophies.h"
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <psprtc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "../cores/pcsx/libpcsxcore/psxcommon.h"
#include "../cores/pcsx/libpcsxcore/plugins.h"
#include "../cores/pcsx/libpcsxcore/psxmem.h"
#include "../cores/pcsx/libpcsxcore/r3000a.h"
#include "../cores/pcsx/libpcsxcore/cdriso.h"
#include "../cores/pcsx/libpcsxcore/misc.h"
#include "../cores/pcsx/frontend/plugin_lib.h"

static unsigned int __attribute__((aligned(16))) psx_gu_list[16384];
static uint16_t __attribute__((aligned(16))) psx_tex_buf[512 * 256];
static uint16_t psx_lut16[65536];
static int psx_lut_ok = 0;
static volatile int psx_emu_running = 0;
static int cur_psx_game = 0;

struct PsxVertex {
    unsigned short u, v;
    short x, y, z;
};

static void psx_init_lut(void) {
    if (psx_lut_ok) return;
    for (int i = 0; i < 65536; i++) {
        int r5 = i & 0x1F, g5 = (i >> 5) & 0x1F, b5 = (i >> 10) & 0x1F;
        int r = ((r5 << 3) - 128) * 110 / 100 + 142;
        int g = ((g5 << 3) - 128) * 110 / 100 + 142;
        int b = ((b5 << 3) - 128) * 110 / 100 + 142;
        r = (r < 0) ? 0 : (r > 255 ? 255 : r);
        g = (g < 0) ? 0 : (g > 255 ? 255 : g);
        b = (b < 0) ? 0 : (b > 255 ? 255 : b);
        int luma = (77 * r + 150 * g + 29 * b) >> 8;
        r = luma + ((r - luma) * 120) / 100;
        g = luma + ((g - luma) * 120) / 100;
        b = luma + ((b - luma) * 120) / 100;
        r = (r < 0) ? 0 : (r > 255 ? 255 : r);
        g = (g < 0) ? 0 : (g > 255 ? 255 : g);
        b = (b < 0) ? 0 : (b > 255 ? 255 : b);
        psx_lut16[i] = (uint16_t)(0x8000 | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3));
    }
    psx_lut_ok = 1;
}

static int psx_vout_open(void) {
    psx_init_lut();
    sceGuInit();
    sceGuStart(GU_DIRECT, psx_gu_list);
    sceGuDrawBuffer(GU_PSM_5551, (void*)0, 512);
    sceGuDispBuffer(480, 272, (void*)(512 * 272 * 2), 512);
    sceGuOffset(2048 - 240, 2048 - 136);
    sceGuViewport(2048, 2048, 480, 272);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    return 0;
}

static void psx_vout_set_mode(int w, int h, int raw_w, int raw_h, int bpp) {
    (void)w; (void)h; (void)raw_w; (void)raw_h; (void)bpp;
}

static void psx_check_ram_trophies(void) {
    if (!psxm) return;
    if (cur_psx_game == 0) {
        uint16_t hp = *(const uint16_t*)(psxm + 0x0C51AC);
        if (hp > 0 && hp <= 200) trophies_unlock(0, 0);
    } else if (cur_psx_game == 1 || cur_psx_game == 2) {
        uint16_t hp = *(const uint16_t*)(psxm + 0x0D65FE);
        if (hp > 0 && hp <= 200) trophies_unlock(1, 0);
    } else if (cur_psx_game == 3) {
        uint16_t hp = *(const uint16_t*)(psxm + 0x0CC27E);
        if (hp > 0 && hp <= 200) trophies_unlock(2, 0);
    }
}

static void psx_vout_flip(const void *vram, int stride, int bgr24,
                          int x, int y, int w, int h, int dims_changed) {
    (void)x; (void)y; (void)dims_changed;
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    if ((pad.Buttons & (PSP_CTRL_START | PSP_CTRL_SELECT)) == (PSP_CTRL_START | PSP_CTRL_SELECT)) {
        psx_emu_running = 0;
        return;
    }

    psx_check_ram_trophies();

    if (vram && w > 0 && h > 0) {
        int cw = (w > 512) ? 512 : w;
        int ch = (h > 256) ? 256 : h;
        const uint8_t *src_bytes = (const uint8_t*)vram + stride;
        for (int row = 0; row < ch; row++) {
            uint16_t *dst = psx_tex_buf + row * 512;
            if (!bgr24) {
                const uint16_t *s16 = (const uint16_t*)(src_bytes + row * 2048);
                for (int col = 0; col < cw; col++) dst[col] = psx_lut16[s16[col]];
            } else {
                const uint8_t *s24 = src_bytes + row * 2048;
                for (int col = 0; col < cw; col++) {
                    uint16_t c15 = ((s24[col*3+2] >> 3) << 10) | ((s24[col*3+1] >> 3) << 5) | (s24[col*3] >> 3);
                    dst[col] = psx_lut16[c15];
                }
            }
        }
        sceKernelDcacheWritebackInvalidateAll();
        sceGuStart(GU_DIRECT, psx_gu_list);
        sceGuClearColor(0xFF000000);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        sceGuTexImage(0, 512, 256, 512, psx_tex_buf);
        struct PsxVertex *v = (struct PsxVertex*)sceGuGetMemory(2 * sizeof(struct PsxVertex));
        v[0].u = 0; v[0].v = 0; v[0].x = 0; v[0].y = 0; v[0].z = 0;
        v[1].u = (unsigned short)cw; v[1].v = (unsigned short)ch; v[1].x = 480; v[1].y = 272; v[1].z = 0;
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
        sceGuFinish();
        sceGuSync(0, 0);
        sceGuSwapBuffers();
    }
}

static void psx_vout_close(void) {
    sceGuTerm();
}

static uint16_t read_psp_pad_psx(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);
    uint16_t b = 0xFFFF;
    if (pad.Buttons & PSP_CTRL_SELECT)   b &= ~(1 << 0);
    if (pad.Buttons & PSP_CTRL_START)    b &= ~(1 << 3);
    if (pad.Buttons & PSP_CTRL_UP)       b &= ~(1 << 4);
    if (pad.Buttons & PSP_CTRL_RIGHT)    b &= ~(1 << 5);
    if (pad.Buttons & PSP_CTRL_DOWN)     b &= ~(1 << 6);
    if (pad.Buttons & PSP_CTRL_LEFT)     b &= ~(1 << 7);
    if (pad.Buttons & PSP_CTRL_LTRIGGER) b &= ~(1 << 10);
    if (pad.Buttons & PSP_CTRL_RTRIGGER) b &= ~(1 << 11);
    if (pad.Buttons & PSP_CTRL_TRIANGLE) b &= ~(1 << 12);
    if (pad.Buttons & PSP_CTRL_CIRCLE)   b &= ~(1 << 13);
    if (pad.Buttons & PSP_CTRL_CROSS)    b &= ~(1 << 14);
    if (pad.Buttons & PSP_CTRL_SQUARE)   b &= ~(1 << 15);
    return b;
}

unsigned char PAD1_startPoll(void) { return 0xFF; }
unsigned char PAD1_poll(unsigned char value, int *more_data) {
    static int byte_idx = 0;
    static uint16_t btns = 0xFFFF;
    if (value == 0x01) { byte_idx = 0; btns = read_psp_pad_psx(); if (more_data) *more_data = 1; return 0xFF; }
    if (byte_idx == 0) { byte_idx = 1; if (more_data) *more_data = 1; return 0x41; }
    if (byte_idx == 1) { byte_idx = 2; if (more_data) *more_data = 1; return 0x5A; }
    if (byte_idx == 2) { byte_idx = 3; if (more_data) *more_data = 1; return (uint8_t)(btns & 0xFF); }
    byte_idx = 0;
    if (more_data) *more_data = 0;
    return (uint8_t)(btns >> 8);
}
unsigned char PAD2_startPoll(void) { return 0xFF; }
unsigned char PAD2_poll(unsigned char value, int *more_data) { (void)value; if (more_data) *more_data = 0; return 0xFF; }
long PAD1_init(long flags) { (void)flags; return 0; }
long PAD1_shutdown(void) { return 0; }
long PAD1_open(void) { return 0; }
long PAD1_close(void) { return 0; }
long PAD1_readPort1(PadDataS *pad) {
    if (pad) { pad->controllerType = 4; pad->buttonStatus = read_psp_pad_psx(); }
    return 0;
}
long PAD2_readPort2(PadDataS *pad) {
    if (pad) { pad->controllerType = 0; pad->buttonStatus = 0xFFFF; }
    return 0;
}

int SysInit(void) {
    if (psxMemInit() == -1) return -1;
    return psxCpuInit();
}
void SysReset(void) { psxCpuReset(); }
void SysPrintf(const char *fmt, ...) { (void)fmt; }
void SysMessage(const char *fmt, ...) { (void)fmt; }
void *SysLoadLibrary(const char *lib) { return (void*)lib; }
void *SysLoadSym(void *lib, const char *sym) { (void)lib; (void)sym; return NULL; }
const char *SysLibError(void) { return NULL; }
void SysCloseLibrary(void *lib) { (void)lib; }
void SysRunGui(void) { psx_emu_running = 0; }
void SysClose(void) { psxCpuShutdown(); psxMemShutdown(); }

static const char* DISC_NAMES[4] = {
    "discs/RE1.cue", "discs/RE2_LEON.cue", "discs/RE2_CLAIRE.cue", "discs/RE3.cue"
};
static const char* DISC_ALT[4] = {
    "discs/RE1.bin", "discs/RE2_LEON.bin", "discs/RE2_CLAIRE.bin", "discs/RE3.bin"
};

int psx_runner_start(int game_slot, char* status_msg, size_t msg_size) {
    if (game_slot < 0 || game_slot > 3) return -1;
    const char *iso_path = NULL;
    SceUID fd = sceIoOpen(DISC_NAMES[game_slot], PSP_O_RDONLY, 0777);
    if (fd >= 0) { sceIoClose(fd); iso_path = DISC_NAMES[game_slot]; }
    else {
        fd = sceIoOpen(DISC_ALT[game_slot], PSP_O_RDONLY, 0777);
        if (fd >= 0) { sceIoClose(fd); iso_path = DISC_ALT[game_slot]; }
    }
    if (!iso_path) {
        if (status_msg && msg_size > 0) snprintf(status_msg, msg_size, "Falta disco: %s", DISC_NAMES[game_slot]);
        return -1;
    }

    cur_psx_game = game_slot;
    menu_bgm_stop();
    hal_video_shutdown();

    memset(&Config, 0, sizeof(Config));
    strcpy(Config.Mcd1, "saves/re_slot1.mcd");
    strcpy(Config.Mcd2, "saves/re_slot2.mcd");
    sceIoMkdir("saves", 0777);
    Config.HLE = 1;
    Config.Xa = 1;
    Config.Mdec = 1;
    Config.Cdda = 1;
    Config.PsxAuto = 1;
    Config.Cpu = CPU_INTERPRETER;
    Config.cycle_multiplier = CYCLE_MULT_DEFAULT;

    static struct rearmed_cbs cbs;
    memset(&cbs, 0, sizeof(cbs));
    cbs.pl_vout_open = psx_vout_open;
    cbs.pl_vout_set_mode = psx_vout_set_mode;
    cbs.pl_vout_flip = psx_vout_flip;
    cbs.pl_vout_close = psx_vout_close;
    cbs.gpu_unai.lighting = 1;
    cbs.gpu_unai.blending = 1;
    GPUrearmedCallbacks(&cbs);

    SetIsoFile(iso_path);
    if (SysInit() == 0) {
        LoadPlugins();
        OpenPlugins(1);
        SysReset();
        CheckCdrom();
        LoadCdrom();
        psx_emu_running = 1;
        while (psx_emu_running) {
            psxCpu->ExecuteBlock(&psxRegs, 0);
        }
        ClosePlugins();
        ReleasePlugins();
        SysClose();
    }

    hal_video_init();
    menu_bgm_set_game(0);
    return 0;
}
void ApplyCheats(void) {}
void Apply_Hacks_Cdrom(void) {}
