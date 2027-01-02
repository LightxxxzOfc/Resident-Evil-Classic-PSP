#include <pspkernel.h>
#include <psppower.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "hal_video.h"
#include "hal_input.h"
#include "menu_bgm.h"
#include "pops_launcher.h"
#include "platform_detect.h"
#include "trophies.h"

PSP_MODULE_INFO("ResidentEvilCol", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(24 * 1024);
PSP_MAIN_THREAD_STACK_SIZE_KB(512);

static volatile int running = 1;
enum {
    SCREEN_WARNING = 0,
    SCREEN_DISCLAIMER,
    SCREEN_DETECT,
    SCREEN_TITLE,
    SCREEN_MENU,
    SCREEN_TROPHIES,
    SCREEN_CREDITS
};

int exit_callback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    running = 0;
    return 0;
}

int callback_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exit_callback, NULL);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc > 0 && argv[0]) {
        char base_dir[256];
        strncpy(base_dir, argv[0], sizeof(base_dir) - 1);
        base_dir[sizeof(base_dir) - 1] = 0;
        char *slash = strrchr(base_dir, '/');
        if (slash) {
            *slash = 0;
            chdir(base_dir);
            sceIoChdir(base_dir);
        }
    }

    int thid = sceKernelCreateThread("update_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);

    scePowerSetClockFrequency(333, 333, 166);
    hal_input_init();
    hal_video_init();
    menu_bgm_init();
    trophies_load();

    int screen_state = SCREEN_WARNING, state_timer = 0;
    int menu_idx = 0;       /* 0: RE1, 1: RE2, 2: RE3, 3: TROFEUS, 4: CREDITOS, 5: SAIR */
    int active_game = 0;    /* Ultimo jogo destacado (0..2) para manter o background */
    int re2_sub_open = 0;
    int re2_char_idx = 0;   /* 0: Leon, 1: Claire */
    int trophy_game = 0;
    int trophy_sel = 0;
    float bg_fade = 0.0f;
    char status_msg[64] = "";
    unsigned long long title_t0 = 0;

    while (running) {
        hal_input_poll();
        uint16_t pressed = hal_input_just_pressed();

        if (screen_state == SCREEN_WARNING) {
            float alpha = (state_timer < 25) ? (state_timer / 25.0f) : ((state_timer > 215) ? ((240 - state_timer) / 25.0f) : 1.0f);
            hal_video_render_warning(alpha);
            sceDisplayWaitVblankStart();
            if (++state_timer >= 240 || (pressed & (GBA_KEY_A | GBA_KEY_START))) {
                screen_state = SCREEN_DISCLAIMER;
                state_timer = 0;
            }
        } else if (screen_state == SCREEN_DISCLAIMER) {
            float alpha = (state_timer < 25) ? (state_timer / 25.0f) : ((state_timer > 305) ? ((330 - state_timer) / 25.0f) : 1.0f);
            hal_video_render_fan_disclaimer(alpha);
            sceDisplayWaitVblankStart();
            if (++state_timer >= 330 || (pressed & (GBA_KEY_A | GBA_KEY_START))) {
                screen_state = SCREEN_DETECT;
                state_timer = 0;
            }
        } else if (screen_state == SCREEN_DETECT) {
            if (state_timer == 10) platform_detect_run(0);
            else if (state_timer == 30) platform_detect_run(1);
            else if (state_timer == 50) platform_detect_run(2);
            int pct = (state_timer * 100) / 90;
            if (pct > 100) pct = 100;
            const char* m_lbl = (state_timer >= 50) ? platform_mode_label() : "Analisando drivers do sistema...";
            const char* e_lbl = (state_timer >= 50) ? platform_engine_label() : "Alocando memoria exclusiva...";
            hal_video_render_detect(pct, m_lbl, e_lbl);
            sceDisplayWaitVblankStart();
            if (++state_timer >= 95) {
                screen_state = SCREEN_TITLE;
                menu_bgm_set_game(0);
                title_t0 = sceKernelGetSystemTimeWide();
            }
        } else if (screen_state == SCREEN_TITLE) {
            unsigned long long elapsed = (unsigned long long)sceKernelGetSystemTimeWide() - title_t0;
            hal_video_render_title((int)(elapsed * 60ULL / 1000000ULL));
            if (pressed & (GBA_KEY_A | GBA_KEY_START)) {
                menu_bgm_play_sfx(2);
                screen_state = SCREEN_MENU;
                bg_fade = 1.0f;
                /* A musica continua tocando sem cortes! */
            }
        } else if (screen_state == SCREEN_TROPHIES) {
            int n = trophies_count(trophy_game);
            if (pressed & GBA_KEY_DOWN) { trophy_sel = (trophy_sel + 1) % n; menu_bgm_play_sfx(1); }
            if (pressed & GBA_KEY_UP)   { trophy_sel = (trophy_sel + n - 1) % n; menu_bgm_play_sfx(1); }
            if (pressed & GBA_KEY_R)    { trophy_game = (trophy_game + 1) % 3; trophy_sel = 0; menu_bgm_play_sfx(1); }
            if (pressed & GBA_KEY_L)    { trophy_game = (trophy_game + 2) % 3; trophy_sel = 0; menu_bgm_play_sfx(1); }
            if (pressed & (GBA_KEY_B | PSP_EXTRA_QUICK_R)) {
                menu_bgm_play_sfx(1);
                screen_state = SCREEN_MENU;
                continue;
            }
            hal_video_render_trophies(trophy_game, trophy_sel);
            sceDisplayWaitVblankStart();
        } else if (screen_state == SCREEN_CREDITS) {
            if (pressed & (GBA_KEY_B | GBA_KEY_A | PSP_EXTRA_QUICK_R)) {
                menu_bgm_play_sfx(1);
                screen_state = SCREEN_MENU;
                continue;
            }
            hal_video_render_credits();
            sceDisplayWaitVblankStart();
        } else {
            if (re2_sub_open) {
                if (pressed & (GBA_KEY_UP | GBA_KEY_DOWN)) {
                    re2_char_idx ^= 1;
                    menu_bgm_play_sfx(1);
                }
                if (pressed & (GBA_KEY_B | PSP_EXTRA_QUICK_R)) {
                    re2_sub_open = 0;
                    menu_bgm_play_sfx(1);
                }
                if (pressed & GBA_KEY_A) {
                    menu_bgm_play_sfx(2);
                    int slot = (re2_char_idx == 0) ? 1 : 2; /* 1: Leon, 2: Claire */
                    pops_launch_game(slot, status_msg, sizeof(status_msg));
                    re2_sub_open = 0;
                }
            } else {
                if (pressed & GBA_KEY_DOWN) {
                    menu_idx = (menu_idx + 1) % 6;
                    status_msg[0] = '\0';
                    menu_bgm_play_sfx(1);
                    if (menu_idx < 3 && active_game != menu_idx) {
                        active_game = menu_idx;
                        bg_fade = 1.0f;
                    }
                }
                if (pressed & GBA_KEY_UP) {
                    menu_idx = (menu_idx + 5) % 6;
                    status_msg[0] = '\0';
                    menu_bgm_play_sfx(1);
                    if (menu_idx < 3 && active_game != menu_idx) {
                        active_game = menu_idx;
                        bg_fade = 1.0f;
                    }
                }
                if (pressed & (GBA_KEY_B | PSP_EXTRA_QUICK_R)) {
                    menu_bgm_play_sfx(1);
                    screen_state = SCREEN_TITLE;
                    title_t0 = sceKernelGetSystemTimeWide();
                    continue;
                }
                if (pressed & GBA_KEY_A) {
                    menu_bgm_play_sfx(2);
                    if (menu_idx == 0) {
                        pops_launch_game(0, status_msg, sizeof(status_msg)); /* RE1 */
                    } else if (menu_idx == 1) {
                        re2_sub_open = 1;
                        re2_char_idx = 0;
                    } else if (menu_idx == 2) {
                        pops_launch_game(3, status_msg, sizeof(status_msg)); /* RE3 */
                    } else if (menu_idx == 3) {
                        trophy_game = active_game;
                        trophy_sel = 0;
                        screen_state = SCREEN_TROPHIES;
                        continue;
                    } else if (menu_idx == 4) {
                        screen_state = SCREEN_CREDITS;
                        continue;
                    } else if (menu_idx == 5) {
                        running = 0;
                    }
                }
            }

            bg_fade = (bg_fade > 0.02f) ? (bg_fade * 0.80f) : 0.0f;
            hal_video_render_menu(menu_idx, active_game, re2_sub_open, re2_char_idx, bg_fade, status_msg);
            sceDisplayWaitVblankStart();
        }
    }

    menu_bgm_shutdown();
    hal_video_shutdown();
    sceKernelExitGame();
    return 0;
}
