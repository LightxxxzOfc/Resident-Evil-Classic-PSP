#include <pspkernel.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>

extern "C" {
#include "emu_runner.h"
#include "hal_video.h"
#include "hal_audio.h"
#include "hal_input.h"
#include "menu_bgm.h"
#include "aspect_cfg.h"
}

#include "core/port/sdl/port.h"
#include "core/r3000a.h"
#include "core/plugins.h"
#include "core/psxcommon.h"
#include "core/cdriso.h"
#include "core/spu/spu_pcsxrearmed/spu_config.h"

unsigned short *SCREEN = NULL;
int SCREEN_WIDTH = 320, SCREEN_HEIGHT = 240;
int config_override_enabled = 0, config_override_active = 0;
struct ps1_controller player_controller[2];

static unsigned short __attribute__((aligned(64))) emu_fb[512 * 512];
static jmp_buf emu_exit_jmp;
static int emu_jmp_ready = 0;
static char current_bios[256] = "HLE", current_iso[256] = "";
static uint16_t pad_state_psx = 0xFFFF;

static const char* GAME_FILES[4][4] = {
    { "games/RE1/EBOOT.PBP", "games/RE1/RE1.pbp", "games/RE1/RE1.chd", "games/RE1/RE1.cue" },
    { "games/RE2_LEON/EBOOT.PBP", "games/RE2_LEON/RE2_LEON.pbp", "games/RE2_LEON/RE2_LEON.chd", "games/RE2_LEON/RE2_LEON.cue" },
    { "games/RE2_CLAIRE/EBOOT.PBP", "games/RE2_CLAIRE/RE2_CLAIRE.pbp", "games/RE2_CLAIRE/RE2_CLAIRE.chd", "games/RE2_CLAIRE/RE2_CLAIRE.cue" },
    { "games/RE3/EBOOT.PBP", "games/RE3/RE3.pbp", "games/RE3/RE3.chd", "games/RE3/RE3.cue" }
};

static int file_exists_psp(const char* path) {
    SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0777);
    if (fd >= 0) { sceIoClose(fd); return 1; }
    return 0;
}

int path_file_exists(const char *path) { return file_exists_psp(path); }
void set_cdrom_name(const char *f) { if (f) strncpy(current_iso, f, sizeof(current_iso)-1); }
void config_get_override_filename(const char *d, char *f) { (void)d; if (f) f[0] = 0; }
int config_load(const char *d) { (void)d; return 0; }
int config_save(const char *d) { (void)d; return 0; }
unsigned get_ticks(void) { return (unsigned)(sceKernelGetSystemTimeWide() / 1000ULL); }
void wait_ticks(unsigned s) { sceKernelDelayThread(s * 1000U); }
int state_load(int s) { (void)s; return -1; }
int state_save(int s) { (void)s; return -1; }
void update_memcards(int l) { (void)l; }
const char *bios_file_get(void) { return current_bios; }
void bios_file_set(const char *f) { if (f) strncpy(current_bios, f, sizeof(current_bios)-1); }
void check_spec_bios(void) {}
int set_rumble_gain(unsigned g) { (void)g; return 0; }
int trigger_rumble(uint8_t l, uint8_t h) { (void)l; (void)h; return 0; }
int SelectGame(void) { return 0; }
int GameMenu(void) { return 0; }
void port_printf(int x, int y, const char *t) { (void)x; (void)y; (void)t; }
void video_clear(void) { memset(emu_fb, 0, sizeof(emu_fb)); }
void video_clear_cache(void) {}

void pad_update(void) {
    uint16_t keys = hal_input_poll();
    if ((keys & GBA_KEY_SELECT) && (keys & GBA_KEY_START)) {
        int sel_yes = 1;
        while (hal_input_poll() & (GBA_KEY_SELECT | GBA_KEY_START)) {
            hal_video_render_pause_dialog(sel_yes);
            sceDisplayWaitVblankStart();
        }
        while (1) {
            hal_input_poll();
            uint16_t jp = hal_input_just_pressed();
            if (jp & (GBA_KEY_LEFT | GBA_KEY_RIGHT)) sel_yes ^= 1;
            if (jp & GBA_KEY_B) break;
            if (jp & GBA_KEY_A) {
                if (sel_yes && emu_jmp_ready) {
                    emu_jmp_ready = 0;
                    longjmp(emu_exit_jmp, 1);
                }
                break;
            }
            hal_video_render_pause_dialog(sel_yes);
            sceDisplayWaitVblankStart();
        }
        keys = hal_input_poll();
    }
    uint16_t psx = 0xFFFF;
    if (keys & GBA_KEY_SELECT) psx &= ~(1 << 0);
    if (keys & GBA_KEY_START)  psx &= ~(1 << 3);
    if (keys & GBA_KEY_UP)     psx &= ~(1 << 4);
    if (keys & GBA_KEY_RIGHT)  psx &= ~(1 << 5);
    if (keys & GBA_KEY_DOWN)   psx &= ~(1 << 6);
    if (keys & GBA_KEY_LEFT)   psx &= ~(1 << 7);
    if (keys & GBA_KEY_L)      psx &= ~(1 << 10);
    if (keys & GBA_KEY_R)      psx &= ~(1 << 11);
    if (keys & GBA_KEY_A)      psx &= ~(1 << 14);
    if (keys & GBA_KEY_B)      psx &= ~(1 << 13);
    if (keys & PSP_EXTRA_MENU)    psx &= ~(1 << 12);
    if (keys & PSP_EXTRA_QUICK_R) psx &= ~(1 << 15);
    pad_state_psx = psx;
}

unsigned short pad_read(int num) { return (num == 0) ? pad_state_psx : 0xFFFF; }
void video_flip(void) {
    hal_video_blit_psx_frame_ex(emu_fb, SCREEN_WIDTH, SCREEN_HEIGHT, aspect_cfg_get() == ASPECT_4_3);
}

int emu_launch_game(int game_slot, char* status_msg, size_t msg_size) {
    if (game_slot < 0 || game_slot > 3) return -1;
    char found_iso[256] = {0};
    for (int i = 0; i < 4; i++) {
        if (file_exists_psp(GAME_FILES[game_slot][i])) {
            strncpy(found_iso, GAME_FILES[game_slot][i], sizeof(found_iso) - 1);
            break;
        }
    }
    if (!found_iso[0]) {
        if (status_msg && msg_size) snprintf(status_msg, msg_size, "Falta: %s", GAME_FILES[game_slot][0]);
        return -1;
    }
    aspect_cfg_set_locked(1);
    menu_bgm_shutdown();
    hal_audio_init();
    hal_video_init_psx_lut();
    SCREEN = emu_fb; SCREEN_WIDTH = 320; SCREEN_HEIGHT = 240;
    memset(emu_fb, 0, sizeof(emu_fb));
    memset(&Config, 0, sizeof(Config));
    Config.PsxAuto = 1; Config.PsxType = PSX_TYPE_NTSC; Config.Cpu = CPU_DYNAREC;
    Config.HLE = 1; Config.SpuIrq = 1; Config.SyncAudio = 1;
    spu_config.iDisabled = 0; spu_config.iUseThread = 0;
    spu_config.iUseInterpolation = 1; spu_config.iVolume = 768;

    const char* bios_list[4] = { "games/bios/scph5501.bin", "games/bios/SCPH5501.BIN", "games/bios/scph1001.bin", "games/bios/SCPH1001.BIN" };
    strcpy(Config.Bios, "HLE");
    for (int b = 0; b < 4; b++) {
        if (file_exists_psp(bios_list[b])) { strncpy(Config.Bios, bios_list[b], sizeof(Config.Bios)-1); Config.HLE = 0; break; }
    }
    strncpy(Config.BiosDir, "games/bios", sizeof(Config.BiosDir)-1);

    SetIsoFile(found_iso);
    if (psxInit() == -1 || LoadPlugins() == -1) {
        psxShutdown(); aspect_cfg_set_locked(0); hal_audio_shutdown(); menu_bgm_init(); menu_bgm_set_game(0);
        if (status_msg && msg_size) snprintf(status_msg, msg_size, "Erro ao iniciar PCSX4ALL");
        return -1;
    }
    psxReset();
    CheckCdrom();
    LoadCdrom();
    if (setjmp(emu_exit_jmp) == 0) {
        emu_jmp_ready = 1;
        psxCpu->Execute();
    }
    emu_jmp_ready = 0;
    ReleasePlugins();
    psxShutdown();
    aspect_cfg_set_locked(0);
    hal_audio_shutdown();
    menu_bgm_init();
    menu_bgm_set_game(0);
    return 0;
}
