extern "C" {
#include "psx_runner.h"
#include "hal_video.h"
#include "hal_input.h"
#include "menu_bgm.h"
#include "trophies.h"
}
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <psprtc.h>
#include <psppower.h>
#include <pspdebug.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#include "port.h"
#include "psxcommon.h"
#include "plugins.h"
#include "psxmem.h"
#include "r3000a.h"
#include "cdriso.h"
#include "misc.h"
#include "sio.h"
#include "gpu/gpu_unai/gpu.h"
#include "spu/spu_pcsxrearmed/spu_config.h"

static unsigned int __attribute__((aligned(16))) psx_gu_list[16384];
static uint16_t __attribute__((aligned(16))) psx_raw_fb[640 * 480];
static uint16_t __attribute__((aligned(16))) psx_tex_buf[512 * 512];
static uint16_t psx_lut16[65536];
static int psx_lut_ok = 0;
static volatile int psx_emu_running = 0;
static int cur_psx_game = 0;

int config_override_enabled = 0;
int config_override_active = 0;
struct ps1_controller player_controller[2];
unsigned short *SCREEN = psx_raw_fb;
int SCREEN_WIDTH = 320;
int SCREEN_HEIGHT = 240;
char sstatesdir[256] = "saves";
char cheatsdir[256] = "cheats";

static char McdPath1[256] = "saves/re_slot1.mcd";
static char McdPath2[256] = "saves/re_slot2.mcd";
static char BiosFile[256] = "";
static uint16_t pad1_state = 0xFFFF;

struct PsxVertex {
    unsigned short u, v;
    short x, y, z;
};

static void psx_log(const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    SceUID fd = sceIoOpen("psx_log.txt", PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777);
    if (fd >= 0) { sceIoWrite(fd, buf, n); sceIoClose(fd); }
}

static int flip_count = 0;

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

static void psx_vout_open(void) {
    psx_init_lut();
    memset(psx_raw_fb, 0, sizeof(psx_raw_fb));
    memset(psx_tex_buf, 0, sizeof(psx_tex_buf));
    SCREEN = psx_raw_fb;
    sceGuInit();
    sceGuStart(GU_DIRECT, psx_gu_list);
    sceGuDrawBuffer(GU_PSM_5551, (void*)0, 512);
    sceGuDispBuffer(480, 272, (void*)(512 * 272 * 2), 512);
    sceGuOffset(2048 - 240, 2048 - 136);
    sceGuViewport(2048, 2048, 480, 272);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void psx_vout_close(void) {
    sceGuTerm();
}

static void psx_check_ram_trophies(void) {
    if (!psxM) return;
    if (cur_psx_game == 0) {
        uint16_t hp = *(const uint16_t*)(psxM + 0x0C51AC);
        if (hp > 0 && hp <= 200) trophies_unlock(0, 0);
    } else if (cur_psx_game == 1 || cur_psx_game == 2) {
        uint16_t hp = *(const uint16_t*)(psxM + 0x0D65FE);
        if (hp > 0 && hp <= 200) trophies_unlock(1, 0);
    } else if (cur_psx_game == 3) {
        uint16_t hp = *(const uint16_t*)(psxM + 0x0CC27E);
        if (hp > 0 && hp <= 200) trophies_unlock(2, 0);
    }
}
extern "C" {

void update_window_size(int w, int h, bool ntsc_fix) {
    // gpulib's vout_port.cpp renders into a fixed 320x240 frontend buffer.
    // PS1 source modes (256/320/368/384/512/640 and 480-line interlace)
    // are scaled or line-skipped before reaching SCREEN; they are not the
    // destination buffer dimensions.
    (void)w;
    (void)h;
    (void)ntsc_fix;
    SCREEN_WIDTH = 320;
    SCREEN_HEIGHT = 240;
    SCREEN = psx_raw_fb;
}

void video_clear(void) {
    memset(psx_raw_fb, 0, sizeof(psx_raw_fb));
}

void video_clear_cache(void) {
    video_clear();
}

void video_flip(void) {
    if (++flip_count <= 5) psx_log("video_flip #%d (%dx%d)\n", flip_count, SCREEN_WIDTH, SCREEN_HEIGHT);
    psx_check_ram_trophies();

    // The gpulib video port writes a fixed 320x240 destination. Keep
    // texture dimensions tied to that output, not to the PS1 source mode.
    const int src_w = 320;
    const int src_h = 240;
    const int cw = src_w;
    const int ch = src_h;
    const int tex_h = 256;

    // The PS1 framebuffer is tightly packed using SCREEN_WIDTH as its stride.
    // PSP GU textures need a matching buffer stride, so repack each row into
    // a 512-pixel-wide, power-of-two texture before uploading it.
    for (int y = 0; y < ch; y++) {
        uint16_t *dst = psx_tex_buf + y * 512;
        const uint16_t *src = psx_raw_fb + y * src_w;
        memcpy(dst, src, cw * sizeof(uint16_t));
        if (cw < 512)
            memset(dst + cw, 0, (512 - cw) * sizeof(uint16_t));
    }

    sceKernelDcacheWritebackRange(psx_tex_buf, 512 * tex_h * sizeof(uint16_t));
    sceGuStart(GU_DIRECT, psx_gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuTexImage(0, 512, tex_h, 512, psx_tex_buf);
    struct PsxVertex *v = (struct PsxVertex*)sceGuGetMemory(2 * sizeof(struct PsxVertex));
    v[0].u = 0; v[0].v = 0; v[0].x = 0; v[0].y = 0; v[0].z = 0;
    v[1].u = (unsigned short)cw; v[1].v = (unsigned short)ch; v[1].x = 480; v[1].y = 272; v[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

void pad_update(void) {
    SceCtrlData pad;
    sceCtrlPeekBufferPositive(&pad, 1);

    if ((pad.Buttons & (PSP_CTRL_START | PSP_CTRL_SELECT)) == (PSP_CTRL_START | PSP_CTRL_SELECT)) {
        psx_emu_running = 0;
        psxCpu->Shutdown();
    }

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
    pad1_state = b;
}

unsigned short pad_read(int num) {
    return (num == 0) ? pad1_state : 0xFFFF;
}

unsigned get_ticks(void) {
    u64 tick;
    sceRtcGetCurrentTick(&tick);
    return (unsigned)(tick / 1000ULL);
}

void wait_ticks(unsigned s) {
    sceKernelDelayThread(s * 1000);
}

void port_printf(int x, int y, const char *text) {
    (void)x; (void)y; (void)text;
}

char *GetMemcardPath(int slot) {
    if (slot == 1) return McdPath1;
    if (slot == 2) return McdPath2;
    return NULL;
}

const char *bios_file_get(void) { return BiosFile; }
void bios_file_set(const char *filename) { strcpy(BiosFile, filename); }
void check_spec_bios(void) {}
void update_memcards(int load_mcd) {
    if (load_mcd & 1) LoadMcd(MCD1, McdPath1);
    if (load_mcd & 2) LoadMcd(MCD2, McdPath2);
}
void Rumble_Init(void) {}
void trigger_rumble(uint8_t low, uint8_t high) { (void)low; (void)high; }
int state_load(int slot) { (void)slot; return -1; }
int state_save(int slot) { (void)slot; return -1; }
int config_load(const char *diskname) { (void)diskname; return 0; }
int config_save(const char *diskname) { (void)diskname; return 0; }
int SelectGame(void) { return 0; }
int GameMenu(void) { return 0; }

void SysPrintf(const char *fmt, ...) { (void)fmt; }
void SysMessage(const char *fmt, ...) { (void)fmt; }
void SysRunGui(void) { psx_emu_running = 0; }
void set_cdrom_name(const char *filepath) { (void)filepath; }
void SetupSound(void);

int getrusage(int who, void *usage) {
    (void)who; (void)usage;
    return 0;
}

} // extern "C"

static const char* DISC_NAMES[4] = {
    "discs/RE1.cue", "discs/RE2_LEON.cue", "discs/RE2_CLAIRE.cue", "discs/RE3.cue"
};
static const char* DISC_ALT[4] = {
    "discs/RE1.bin", "discs/RE2_LEON.bin", "discs/RE2_CLAIRE.bin", "discs/RE3.bin"
};

extern "C" int psx_runner_start(int game_slot, char* status_msg, size_t msg_size) {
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

    scePowerSetClockFrequency(333, 333, 166);

    memset(&Config, 0, sizeof(Config));
    memset(player_controller, 0, sizeof(player_controller));
    player_controller[0].id = 0x41;
    player_controller[0].joy_left_ax0 = 127;
    player_controller[0].joy_left_ax1 = 127;
    player_controller[0].joy_right_ax0 = 127;
    player_controller[0].joy_right_ax1 = 127;

    sceIoMkdir("saves", 0777);
    Config.McdSlot1 = 1;
    Config.McdSlot2 = 2;
    SceUID bfd = sceIoOpen("bios/scph1001.bin", PSP_O_RDONLY, 0777);
    if (bfd >= 0) {
        sceIoClose(bfd);
        strcpy(BiosFile, "bios/scph1001.bin");
        Config.HLE = 0;
    } else {
        Config.HLE = 1;
    }
    Config.Xa = 1;
    Config.Mdec = 1;
    Config.Cdda = 1;
    Config.PsxAuto = 1;
    Config.Cpu = CPU_DYNAREC;
    Config.SpuUpdateFreq = SPU_UPDATE_FREQ_1;
    Config.ForcedXAUpdates = FORCED_XA_UPDATES_AUTO;
    Config.FrameLimit = 0;
    Config.FrameSkip = 1;

    spu_config.iHaveConfiguration = 1;
    spu_config.iDisabled = 0;
    spu_config.iUseReverb = 0;
    spu_config.iUseInterpolation = 0;
    spu_config.iVolume = 1024;
    spu_config.iUseThread = 0;
    spu_config.iUseFixedUpdates = 1;
    spu_config.iTempo = 1;

    gpu_unai_config_ext.lighting = 1;
    gpu_unai_config_ext.fast_lighting = 1;
    gpu_unai_config_ext.blending = 1;
    gpu_unai_config_ext.dithering = 0;
    gpu_unai_config_ext.ntsc_fix = 1;
    gpu_unai_config_ext.pixel_skip = 0;

    sceIoRemove("psx_log.txt");
    psx_log("ISO: %s\n", iso_path);
    SetIsoFile(iso_path);
    int r_init = psxInit();
    psx_log("psxInit() = %d\n", r_init);
    if (r_init == 0) {
        // LoadPlugins() initializes the SPU and SPUopen() owns audio
        // backend startup. Calling SetupSound() here would initialize the
        // PSP audio channel/thread twice.
        int r_plug = LoadPlugins();
        psx_log("LoadPlugins() = %d\n", r_plug);
        if (r_plug == 0) {
            psxReset();
            int r_chk = CheckCdrom();
            int r_ld = LoadCdrom();
            psx_log("CheckCdrom() = %d | LoadCdrom() = %d | ID: %s\n", r_chk, r_ld, CdromId);
            
            if (r_chk == 0 && r_ld == 0) {
                LoadMcd(MCD1, McdPath1);
                LoadMcd(MCD2, McdPath2);
                psx_vout_open();
                psx_emu_running = 1;
                psx_log("Entrando em psxCpu->Execute()...\n");
                psxCpu->Execute();
                psx_log("Saiu de psxCpu->Execute()\n");
                psx_vout_close();
            } else {
                
            }
            ReleasePlugins();
        } else {
            
        }
        psxShutdown();
    } else {
        
    }

    hal_video_init();
    menu_bgm_set_game(0);
    return 0;
}
