#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>

#include "hal_video.h"
#include "trophies.h"
#include "assets/backgrounds.h"
#include "assets/logos.h"
#include "assets/title_screen.h"
#include "assets/font8x8.h"

#define PSP_BUF_WIDTH  512
#define PSP_SCR_WIDTH  480
#define PSP_SCR_HEIGHT 272

static unsigned int __attribute__((aligned(16))) gu_list[65536];
static uint32_t __attribute__((aligned(64))) clean_logos[3][256 * 128];
static int logos_cleaned = 0;

typedef struct { unsigned short u, v; short x, y, z; } TexVertex;
typedef struct { unsigned int color; short x, y, z; } ColorVertex;

static unsigned int apply_alpha(unsigned int color, float alpha) {
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;
    unsigned int a = (unsigned int)(((color >> 24) & 0xFF) * alpha);
    return (a << 24) | (color & 0x00FFFFFF);
}

static void gu_draw_rect(int x, int y, int w, int h, unsigned int color) {
    sceGuDisable(GU_TEXTURE_2D);
    ColorVertex* v = (ColorVertex*)sceGuGetMemory(2 * sizeof(ColorVertex));
    v[0].color = color; v[0].x = x;     v[0].y = y;     v[0].z = 0;
    v[1].color = color; v[1].x = x + w; v[1].y = y + h; v[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
    sceGuEnable(GU_TEXTURE_2D);
}

static void gu_draw_hgrad_rect(int x, int y, int w, int h, unsigned int left_col, unsigned int right_col) {
    sceGuDisable(GU_TEXTURE_2D);
    ColorVertex* v = (ColorVertex*)sceGuGetMemory(4 * sizeof(ColorVertex));
    v[0].color = left_col;  v[0].x = x;     v[0].y = y;     v[0].z = 0;
    v[1].color = right_col; v[1].x = x + w; v[1].y = y;     v[1].z = 0;
    v[2].color = left_col;  v[2].x = x;     v[2].y = y + h; v[2].z = 0;
    v[3].color = right_col; v[3].x = x + w; v[3].y = y + h; v[3].z = 0;
    sceGuDrawArray(GU_TRIANGLE_STRIP, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 4, 0, v);
    sceGuEnable(GU_TEXTURE_2D);
}

static void gu_draw_text_scale(int x, int y, const char* str, unsigned int color, int sx, int sy) {
    if (!str) return;
    int pixels = 0;
    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];
        if (c < 32 || c > 127) c = '?';
        for (int row = 0; row < 8; row++)
            pixels += __builtin_popcount((uint8_t)font8x8_basic[c - 32][row]);
    }
    if (!pixels) return;
    sceGuDisable(GU_TEXTURE_2D);
    ColorVertex* v = (ColorVertex*)sceGuGetMemory(pixels * 2 * sizeof(ColorVertex));
    int n = 0, cx = x;
    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];
        if (c < 32 || c > 127) c = '?';
        for (int row = 0; row < 8; row++) {
            uint8_t bits = (uint8_t)font8x8_basic[c - 32][row];
            for (int col = 0; col < 8; col++) {
                if (!(bits & (1 << col))) continue;
                v[n].color = color; v[n].x = cx + col * sx;       v[n].y = y + row * sy;       v[n].z = 0; n++;
                v[n].color = color; v[n].x = cx + (col + 1) * sx; v[n].y = y + (row + 1) * sy; v[n].z = 0; n++;
            }
        }
        cx += 8 * sx;
    }
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D, n, 0, v);
    sceGuEnable(GU_TEXTURE_2D);
}

static void gu_draw_text(int x, int y, const char* str, unsigned int color) {
    gu_draw_text_scale(x, y, str, color, 1, 1);
}

static void gu_draw_text_centered(int y, const char* str, unsigned int color, int sx, int sy) {
    if (!str) return;
    gu_draw_text_scale((PSP_SCR_WIDTH - ((int)strlen(str) * 8 * sx)) / 2, y, str, color, sx, sy);
}

static void prepare_clean_logos(void) {
    if (logos_cleaned) return;
    const uint32_t* raw[3] = { logo_re1_tex, logo_re2_tex, logo_re3_tex };
    for (int g = 0; g < 3; g++) {
        for (int i = 0; i < 256 * 128; i++) {
            uint32_t p = raw[g][i];
            uint32_t a = (p >> 24) & 0xFF;
            clean_logos[g][i] = (a < 0x30) ? 0x00000000 : p;
        }
    }
    sceKernelDcacheWritebackRange(clean_logos, sizeof(clean_logos));
    logos_cleaned = 1;
}

static const uint16_t* get_bg_tex(int idx) {
    int m = ((idx % 3) + 3) % 3;
    return (m == 0) ? bg_re1_tex : ((m == 1) ? bg_re2_tex : bg_re3_tex);
}

static const uint32_t* get_logo_tex(int idx) {
    prepare_clean_logos();
    int m = ((idx % 3) + 3) % 3;
    return (const uint32_t*)(0x40000000 | (uintptr_t)clean_logos[m]);
}

void hal_video_init(void) {
    prepare_clean_logos();
    sceGuInit();
    sceGuStart(GU_DIRECT, gu_list);
    sceGuDrawBuffer(GU_PSM_5551, (void*)0, PSP_BUF_WIDTH);
    sceGuDispBuffer(PSP_SCR_WIDTH, PSP_SCR_HEIGHT, (void*)(PSP_BUF_WIDTH * PSP_SCR_HEIGHT * 2), PSP_BUF_WIDTH);
    sceGuDepthBuffer((void*)(PSP_BUF_WIDTH * PSP_SCR_HEIGHT * 4), PSP_BUF_WIDTH);
    sceGuOffset(2048 - (PSP_SCR_WIDTH / 2), 2048 - (PSP_SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, PSP_SCR_WIDTH, PSP_SCR_HEIGHT);
    sceGuScissor(0, 0, PSP_SCR_WIDTH, PSP_SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

void hal_video_free_title(void) {}
void hal_video_shutdown(void) { sceGuTerm(); }

void hal_video_render_warning(float alpha) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuEnable(GU_BLEND);
    unsigned int t_col = apply_alpha(0xFF2222FF, alpha);
    unsigned int b_col = apply_alpha(0xFFDDDDDD, alpha);
    gu_draw_text_centered(68,  "AVISO", t_col, 2, 2);
    gu_draw_text_centered(108, "Este jogo contem cenas explicitas de violencia", b_col, 1, 1);
    gu_draw_text_centered(122, "e terror.", b_col, 1, 1);
    gu_draw_text_centered(146, "Jogue em um ambiente bem iluminado e mantenha", b_col, 1, 1);
    gu_draw_text_centered(160, "distancia confortavel da tela do PSP.", b_col, 1, 1);
    sceGuDisable(GU_BLEND);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

void hal_video_render_fan_disclaimer(float alpha) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuEnable(GU_BLEND);
    unsigned int ac_col = apply_alpha(0xFF3333EE, alpha);
    unsigned int wh_col = apply_alpha(0xFFFFFFFF, alpha);
    unsigned int gr_col = apply_alpha(0xFFCCCCCC, alpha);
    unsigned int yt_col = apply_alpha(0xFF4444FF, alpha);
    gu_draw_rect(36, 38, 408, 1, apply_alpha(0xFF442222, alpha));
    gu_draw_text_centered(48,  "PROJETO FEITO DE FA PARA FA", ac_col, 1, 1);
    gu_draw_rect(36, 62, 408, 1, apply_alpha(0xFF442222, alpha));
    gu_draw_text_centered(78,  "Esta coletanea foi desenvolvida gratuitamente,", wh_col, 1, 1);
    gu_draw_text_centered(92,  "feita de fa para fa, sem fins lucrativos.", wh_col, 1, 1);
    gu_draw_text_centered(116, "Todos os direitos das obras, marcas e personagens", gr_col, 1, 1);
    gu_draw_text_centered(130, "pertencem a Capcom e PlayStation.", gr_col, 1, 1);
    gu_draw_text_centered(158, "Se voce gostou e quer apoiar os proximos ports,", wh_col, 1, 1);
    gu_draw_text_centered(172, "deixe o like e inscreva-se no canal do criador", wh_col, 1, 1);
    gu_draw_text_centered(186, "no YouTube, pois ajuda muito:", wh_col, 1, 1);
    gu_draw_text_centered(210, "YouTube: @LightxzSSS", yt_col, 2, 2);
    sceGuDisable(GU_BLEND);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

void hal_video_render_title(int timer) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF050202);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);

    float zoom = (timer < 45) ? (1.0f - (timer / 45.0f)) : 0.0f;
    zoom = zoom * zoom;
    int u0 = (int)(26.0f * zoom);
    int v0 = (int)(14.0f * zoom);
    int u1 = 512 - u0;
    int v1 = 272 - v0;

    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_DECAL, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexImage(0, 512, 512, 512, title_bg_tex);
    sceGuTexFlush();

    TexVertex* tv = (TexVertex*)sceGuGetMemory(2 * sizeof(TexVertex));
    tv[0].u = u0; tv[0].v = v0; tv[0].x = 0;   tv[0].y = 0;   tv[0].z = 0;
    tv[1].u = u1; tv[1].v = v1; tv[1].x = 480; tv[1].y = 272; tv[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, tv);

    if (timer >= 20) {
        float pulse = 0.55f + 0.45f * sinf((timer - 20) * 0.11f);
        unsigned int pcol = apply_alpha(0xFFFFFFFF, pulse);
        sceGuEnable(GU_BLEND);
        sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
        sceGuTexMode(GU_PSM_8888, 0, 0, 0);
        sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
        sceGuTexImage(0, 512, 64, 512, title_press_tex);
        sceGuTexFlush();
        sceGuColor(pcol);

        TexVertex* pv = (TexVertex*)sceGuGetMemory(2 * sizeof(TexVertex));
        pv[0].u = 0;   pv[0].v = 0;  pv[0].x = 0;   pv[0].y = 216; pv[0].z = 0;
        pv[1].u = 512; pv[1].v = 48; pv[1].x = 480; pv[1].y = 264; pv[1].z = 0;
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, pv);
        sceGuColor(0xFFFFFFFF);
        sceGuDisable(GU_BLEND);
    }

    if (timer < 25) {
        sceGuEnable(GU_BLEND);
        gu_draw_rect(0, 0, 480, 272, apply_alpha(0xFF000000, 1.0f - (timer / 25.0f)));
        sceGuDisable(GU_BLEND);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

static void draw_dmc_cursor_wings(int y_center) {
    gu_draw_rect(10, y_center - 1, 10, 2, 0xFF2222EE);
    gu_draw_rect(14, y_center - 5, 2, 10, 0xFF2222EE);
    gu_draw_rect(192, y_center - 1, 10, 2, 0xFF2222EE);
    gu_draw_rect(196, y_center - 5, 2, 10, 0xFF2222EE);
}

void hal_video_render_menu(int menu_idx, int active_game, int re2_sub_open, int re2_char_idx, float bg_fade, const char* status_msg) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF080404);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);

    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_DECAL, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexImage(0, 512, 512, 512, get_bg_tex(active_game));
    sceGuTexFlush();

    TexVertex* bgv = (TexVertex*)sceGuGetMemory(2 * sizeof(TexVertex));
    bgv[0].u = 0;   bgv[0].v = 0;   bgv[0].x = 0;   bgv[0].y = 0;   bgv[0].z = 0;
    bgv[1].u = 512; bgv[1].v = 272; bgv[1].x = 480; bgv[1].y = 272; bgv[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, bgv);

    if (bg_fade > 0.01f) {
        sceGuEnable(GU_BLEND);
        gu_draw_rect(0, 0, 480, 272, apply_alpha(0xFF000000, bg_fade * 0.65f));
        sceGuDisable(GU_BLEND);
    }

    sceGuEnable(GU_BLEND);
    gu_draw_hgrad_rect(0, 0, 235, 272, 0xCC060304, 0x00060304);
    gu_draw_rect(16, 16, 1, 232, 0x552222AA);

    int logo_y[3] = { 16, 62, 108 };
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);

    for (int g = 0; g < 3; g++) {
        int is_sel = (menu_idx == g);
        int lw = is_sel ? 164 : 136;
        int lh = (g == 2) ? (is_sel ? 56 : 46) : (is_sel ? 44 : 36);
        int lx = is_sel ? 24  : 36;
        int ly = logo_y[g] + (is_sel ? 0 : 4);

        if (is_sel) {
            gu_draw_rect(18, ly + 4, 178, lh - 8, 0x331111AA);
            draw_dmc_cursor_wings(ly + lh / 2);
            sceGuColor(0xFFFFFFFF);
        } else {
            sceGuColor(0x88BBBBBB);
        }

        sceGuEnable(GU_TEXTURE_2D);
        sceGuTexImage(0, 256, 128, 256, get_logo_tex(g));
        sceGuTexFlush();

        TexVertex* lv = (TexVertex*)sceGuGetMemory(2 * sizeof(TexVertex));
        lv[0].u = 0;   lv[0].v = 0;   lv[0].x = lx;      lv[0].y = ly;      lv[0].z = 0;
        lv[1].u = 256; lv[1].v = 128; lv[1].x = lx + lw; lv[1].y = ly + lh; lv[1].z = 0;
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, lv);
    }
    sceGuColor(0xFFFFFFFF);

    const char* extra_labels[3] = { "TROFEUS", "CREDITOS", "SAIR" };
    int extra_y[3] = { 168, 192, 216 };
    for (int e = 0; e < 3; e++) {
        int idx = 3 + e;
        int is_sel = (menu_idx == idx);
        int ty = extra_y[e];
        if (is_sel) {
            gu_draw_rect(22, ty - 3, 168, 16, 0x551818BB);
            draw_dmc_cursor_wings(ty + 5);
            gu_draw_text_scale(62, ty + 1, extra_labels[e], 0xFFFFFFFF, 1, 1);
        } else {
            gu_draw_text_scale(62, ty + 1, extra_labels[e], 0xFF9999AA, 1, 1);
        }
    }

    if (re2_sub_open) {
        gu_draw_rect(0, 0, 480, 272, 0x99000000);
        int bx = 135, by = 82, bw = 220, bh = 104;
        gu_draw_rect(bx - 2, by - 2, bw + 4, bh + 4, 0xFF2222DD);
        gu_draw_rect(bx, by, bw, bh, 0xEE0D080A);
        gu_draw_rect(bx + 10, by + 24, bw - 20, 1, 0xFF3333AA);
        gu_draw_text(bx + 24, by + 10, "RESIDENT EVIL 2 - PERSONAGEM", 0xFF5555FF);

        if (re2_char_idx == 0) {
            gu_draw_rect(bx + 12, by + 34, bw - 24, 24, 0x772222CC);
            gu_draw_rect(bx + 12, by + 34, 3, 24, 0xFF3333FF);
        }
        gu_draw_text(bx + 24, by + 42, "LEON S. KENNEDY  (DISCO 1)", re2_char_idx == 0 ? 0xFFFFFFFF : 0xFF888899);

        if (re2_char_idx == 1) {
            gu_draw_rect(bx + 12, by + 64, bw - 24, 24, 0x772222CC);
            gu_draw_rect(bx + 12, by + 64, 3, 24, 0xFF3333FF);
        }
        gu_draw_text(bx + 24, by + 72, "CLAIRE REDFIELD  (DISCO 2)", re2_char_idx == 1 ? 0xFFFFFFFF : 0xFF888899);
    }

    gu_draw_rect(0, 254, 480, 18, 0xCC060304);
    if (re2_sub_open) {
        gu_draw_text(14,  259, "[X] Iniciar Campanha", 0xFFFFFFFF);
        gu_draw_text(210, 259, "[O] Cancelar", 0xFFCCCCCC);
    } else {
        gu_draw_text(14,  259, "[CIMA/BAIXO] Selecionar", 0xFFCCCCCC);
        gu_draw_text(215, 259, "[X] Confirmar", 0xFFFFFFFF);
        gu_draw_text(345, 259, "[O] Tela Titulo", 0xFFCCCCCC);
    }

    if (status_msg && status_msg[0] != 0) {
        gu_draw_rect(60, 118, 360, 32, 0xF0120608);
        gu_draw_rect(60, 118, 360, 2, 0xFF3333EE);
        gu_draw_rect(60, 148, 360, 2, 0xFF3333EE);
        gu_draw_text_centered(130, status_msg, 0xFFFFFFFF, 1, 1);
    }

    sceGuDisable(GU_BLEND);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

static void gu_draw_ra_badge(int x, int y, int idx, int unlocked) {
    unsigned int border = unlocked ? 0xFF00CCFF : 0xFF4A4A52;
    unsigned int inner  = unlocked ? 0xFF282018 : 0xFF1A1A20;
    unsigned int icon   = unlocked ? 0xFF33D7FF : 0xFF555560;
    gu_draw_rect(x, y, 28, 28, border);
    gu_draw_rect(x + 2, y + 2, 24, 24, inner);
    if (!unlocked) {
        gu_draw_rect(x + 10, y + 6, 8, 6, icon);
        gu_draw_rect(x + 12, y + 8, 4, 4, inner);
        gu_draw_rect(x + 8, y + 12, 12, 10, icon);
        return;
    }
    int style = idx % 3;
    if (style == 0) {
        gu_draw_rect(x + 12, y + 5, 4, 18, icon);
        gu_draw_rect(x + 5, y + 12, 18, 4, icon);
        gu_draw_rect(x + 8, y + 8, 12, 12, 0xFF0088CC);
        gu_draw_rect(x + 11, y + 11, 6, 6, 0xFFFFFFFF);
    } else if (style == 1) {
        gu_draw_rect(x + 12, y + 5, 4, 18, icon);
        gu_draw_rect(x + 7, y + 10, 14, 4, icon);
        gu_draw_rect(x + 9, y + 16, 10, 3, icon);
    } else {
        gu_draw_rect(x + 7, y + 6, 14, 10, icon);
        gu_draw_rect(x + 5, y + 8, 2, 5, icon);
        gu_draw_rect(x + 21, y + 8, 2, 5, icon);
        gu_draw_rect(x + 12, y + 16, 4, 4, icon);
        gu_draw_rect(x + 9, y + 20, 10, 3, icon);
    }
}

void hal_video_render_trophies(int game, int selected) {
    const int rows = 4;
    int total = trophies_count(game);
    int unlocked = trophies_unlocked_count(game);
    int n = (total > 0) ? total : 1;
    int pct = (total > 0) ? (unlocked * 100) / total : 0;
    int pts_have = unlocked * 25;
    int pts_total = total * 25;
    int top = selected - rows / 2;
    if (top > n - rows) top = n - rows;
    if (top < 0) top = 0;

    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF14100E);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);

    const char* tab_names[3] = { "RESIDENT EVIL 1", "RESIDENT EVIL 2", "RESIDENT EVIL 3" };
    for (int t = 0; t < 3; t++) {
        int tx = 14 + t * 152;
        int is_cur = (t == game);
        gu_draw_rect(tx, 6, 148, 19, is_cur ? 0xFF3A281A : 0xFF1D1714);
        if (is_cur) {
            gu_draw_rect(tx, 6, 148, 2, 0xFF00CCFF);
            gu_draw_rect(tx, 23, 148, 2, 0xFF00CCFF);
        }
        gu_draw_text(tx + 13, 11, tab_names[t], is_cur ? 0xFF33D7FF : 0xFF888890);
    }

    gu_draw_rect(14, 29, 452, 34, 0xFF221A16);
    gu_draw_rect(14, 29, 452, 1, 0xFF665533);
    gu_draw_rect(14, 62, 452, 1, 0xFF665533);

    char line[80];
    snprintf(line, sizeof(line), "CONQUISTAS: %d/%d (%d%%)   -   PONTOS RA: %d / %d",
             unlocked, total, pct, pts_have, pts_total);
    gu_draw_text(24, 34, line, 0xFFEEEEEE);

    gu_draw_rect(24, 48, 432, 8, 0xFF120E0C);
    int fill_w = (total > 0) ? (430 * unlocked) / total : 0;
    if (fill_w > 0) {
        gu_draw_rect(25, 49, fill_w, 6, (pct == 100) ? 0xFF33CC44 : 0xFF00B8EE);
    }

    for (int r = 0; r < rows && top + r < total; r++) {
        int i = top + r;
        int y = 68 + r * 45;
        int sel = (i == selected);
        const TrophyStamp* st = trophies_stamp(game, i);

        gu_draw_rect(14, y, 444, 41, sel ? 0xFF362820 : 0xFF1E1815);
        if (sel) {
            gu_draw_rect(14, y, 444, 1, 0xFF00CCFF);
            gu_draw_rect(14, y + 40, 444, 1, 0xFF00CCFF);
            gu_draw_rect(14, y, 3, 41, 0xFF00CCFF);
        }

        gu_draw_ra_badge(22, y + 6, i, st->unlocked);

        gu_draw_text(58, y + 5, trophies_title(game, i),
                     st->unlocked ? 0xFF33D7FF : 0xFF9999A2);
        gu_draw_text(58, y + 18, trophies_desc(game, i),
                     st->unlocked ? 0xFFFFFFFF : 0xFF6E6E78);

        if (st->unlocked) {
            snprintf(line, sizeof(line), "Desbloqueado em %02d/%02d/%04d %02d:%02d",
                     st->day, st->month, st->year, st->hour, st->minute);
            gu_draw_text(58, y + 30, line, 0xFF66CC66);
        } else {
            gu_draw_text(58, y + 30, "Bloqueado - 25 Pontos RA", 0xFF55555E);
        }
    }

    if (total > rows) {
        gu_draw_rect(462, 68, 4, 176, 0xFF221A16);
        int bar_h = (176 * rows) / total;
        if (bar_h < 16) bar_h = 16;
        int bar_y = 68 + ((176 - bar_h) * top) / (total - rows);
        gu_draw_rect(462, bar_y, 4, bar_h, 0xFF00B8EE);
    }

    gu_draw_rect(0, 254, 480, 18, 0xFF0E0B0A);
    gu_draw_text(14,  259, "[L / R] Alternar Jogo", 0xFF33D7FF);
    gu_draw_text(210, 259, "[CIMA/BAIXO] Navegar", 0xFFCCCCCC);
    gu_draw_text(395, 259, "[O] Voltar", 0xFFFFFFFF);
    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

void hal_video_render_credits(void) {
sceGuStart(GU_DIRECT, gu_list);
sceGuClearColor(0xFF0A0405);
sceGuClear(GU_COLOR_BUFFER_BIT);
sceGuDisable(GU_ALPHA_TEST);
sceGuDisable(GU_BLEND);
gu_draw_rect(24, 18, 432, 2, 0xFF2222CC);
gu_draw_text_centered(26, "RESIDENT EVIL CLASSIC COLLECTION - PSP", 0xFFFFFFFF, 1, 1);
gu_draw_rect(24, 40, 432, 2, 0xFF2222CC);
gu_draw_text_centered(58,  "DESENVOLVIMENTO DO PORT & LAUNCHER", 0xFF4444FF, 1, 1);
gu_draw_text_centered(74,  "Criado e desenvolvido por: @LightxzSSS", 0xFFFFFFFF, 1, 1);
gu_draw_text_centered(102, "RECURSOS DA COLETANEA", 0xFF4444FF, 1, 1);
gu_draw_text_centered(118, "- Menu Unificado estilo HD Collection (PSPSDK / GU)", 0xFFDDDDDD, 1, 1);
gu_draw_text_centered(132, "- Suporte nativo via POPS (RE1, RE2 Dual Disc, RE3)", 0xFFDDDDDD, 1, 1);
gu_draw_text_centered(146, "- Sistema de Trofeus em Tempo Real por Sessao", 0xFFDDDDDD, 1, 1);
gu_draw_text_centered(176, "DIREITOS AUTORAIS", 0xFF4444FF, 1, 1);
gu_draw_text_centered(192, "Resident Evil e marca registrada da Capcom Co., Ltd.", 0xFFAAAAAA, 1, 1);
gu_draw_text_centered(206, "Projeto gratuito feito de fa para fa.", 0xFFAAAAAA, 1, 1);
gu_draw_rect(0, 254, 480, 18, 0xFF060304);
gu_draw_text_centered(259, "Pressione [O] ou [X] para voltar ao menu", 0xFFFFFFFF, 1, 1);
sceGuFinish();
sceGuSync(0, 0);
sceGuSwapBuffers();
}

void hal_video_render_detect(int progress, const char* mode_lbl, const char* eng_lbl) {
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF0A0608);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);

    gu_draw_rect(60, 82, 360, 108, 0xFF161012);
    gu_draw_rect(60, 82, 360, 2, 0xFF3333DD);
    gu_draw_rect(60, 188, 360, 2, 0xFF3333DD);

    gu_draw_text_centered(94, "VERIFICANDO AMBIENTE DE HARDWARE...", 0xFFFFFFFF, 1, 1);

    gu_draw_rect(85, 114, 310, 12, 0xFF0A0608);
    int w = (progress < 0) ? 0 : ((progress > 100) ? 306 : (306 * progress) / 100);
    if (w > 0) gu_draw_rect(87, 116, w, 8, 0xFF3333EE);

    if (mode_lbl && mode_lbl[0]) {
        gu_draw_text_centered(138, mode_lbl, 0xFF33D7FF, 1, 1);
    }
    if (eng_lbl && eng_lbl[0]) {
        gu_draw_text_centered(156, eng_lbl, 0xFF66CC66, 1, 1);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

static uint16_t __attribute__((aligned(64))) psx_color_lut[65536];
static uint16_t __attribute__((aligned(64))) psx_tex_buf[512 * 512];
static int psx_lut_ready = 0;

static inline int clamp_i(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

void hal_video_init_psx_lut(void) {
    if (psx_lut_ready) return;
    const float brightness = 0.10f;
    const float contrast   = 1.10f;
    const float saturation = 1.20f;

    for (int i = 0; i < 65536; i++) {
        float r = ((i >> 0)  & 0x1F) / 31.0f;
        float g = ((i >> 5)  & 0x1F) / 31.0f;
        float b = ((i >> 10) & 0x1F) / 31.0f;

        r = (r - 0.5f) * contrast + 0.5f + brightness;
        g = (g - 0.5f) * contrast + 0.5f + brightness;
        b = (b - 0.5f) * contrast + 0.5f + brightness;

        float lum = 0.299f * r + 0.587f * g + 0.114f * b;
        r = lum + (r - lum) * saturation;
        g = lum + (g - lum) * saturation;
        b = lum + (b - lum) * saturation;

        int r5 = clamp_i((int)(r * 31.0f + 0.5f), 0, 31);
        int g5 = clamp_i((int)(g * 31.0f + 0.5f), 0, 31);
        int b5 = clamp_i((int)(b * 31.0f + 0.5f), 0, 31);

        psx_color_lut[i] = (uint16_t)(0x8000 | (b5 << 10) | (g5 << 5) | r5);
    }
    psx_lut_ready = 1;
}

void hal_video_blit_psx_frame(const uint16_t* vram_rgb555, int width, int height) {
    if (!vram_rgb555 || width <= 0 || height <= 0) return;
    if (!psx_lut_ready) hal_video_init_psx_lut();
    if (width > 512) width = 512;
    if (height > 512) height = 512;

    for (int y = 0; y < height; y++) {
        const uint16_t* src = vram_rgb555 + (y * width);
        uint16_t* dst = psx_tex_buf + (y * 512);
        for (int x = 0; x < width; x++) {
            dst[x] = psx_color_lut[src[x]];
        }
    }
    sceKernelDcacheWritebackRange(psx_tex_buf, height * 512 * sizeof(uint16_t));

    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_DECAL, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexImage(0, 512, 512, 512, psx_tex_buf);
    sceGuTexFlush();

    int slice_w = 64;
    for (int x = 0; x < width; x += slice_w) {
        int cw = (x + slice_w > width) ? (width - x) : slice_w;
        float x0 = (float)x * 480.0f / (float)width;
        float x1 = (float)(x + cw) * 480.0f / (float)width;

        TexVertex* v = (TexVertex*)sceGuGetMemory(2 * sizeof(TexVertex));
        v[0].u = x;      v[0].v = 0;      v[0].x = (short)x0; v[0].y = 0;   v[0].z = 0;
        v[1].u = x + cw; v[1].v = height; v[1].x = (short)x1; v[1].y = 272; v[1].z = 0;
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}


void hal_video_blit_psx_frame_ex(const uint16_t* vram_rgb555, int width, int height, int aspect_4_3) {
    if (!vram_rgb555 || width <= 0 || height <= 0) return;
    if (width > 512) width = 512;
    if (height > 512) height = 512;

    for (int y = 0; y < height; y++) {
        const uint16_t* src = vram_rgb555 + (y * width);
        uint16_t* dst = psx_tex_buf + (y * 512);
        for (int x = 0; x < width; x++) {
            dst[x] = psx_color_lut[src[x]];
        }
    }
    sceKernelDcacheWritebackRange(psx_tex_buf, height * 512 * sizeof(uint16_t));

    float dst_w = aspect_4_3 ? 362.0f : 480.0f;
    float dst_x0 = (480.0f - dst_w) * 0.5f;

    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(0xFF000000);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_BLEND);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_5551, 0, 0, 0);
    sceGuTexFunc(GU_TFX_DECAL, GU_TCC_RGB);
    sceGuTexFilter(GU_LINEAR, GU_LINEAR);
    sceGuTexImage(0, 512, 512, 512, psx_tex_buf);
    sceGuTexFlush();

    int slice_w = 64;
    for (int x = 0; x < width; x += slice_w) {
        int cw = (x + slice_w > width) ? (width - x) : slice_w;
        float x0 = dst_x0 + ((float)x * dst_w / (float)width);
        float x1 = dst_x0 + ((float)(x + cw) * dst_w / (float)width);

        TexVertex* v = (TexVertex*)sceGuGetMemory(2 * sizeof(TexVertex));
        v[0].u = x;      v[0].v = 0;      v[0].x = (short)x0; v[0].y = 0;   v[0].z = 0;
        v[1].u = x + cw; v[1].v = height; v[1].x = (short)x1; v[1].y = 272; v[1].z = 0;
        sceGuDrawArray(GU_SPRITES, GU_TEXTURE_16BIT | GU_VERTEX_16BIT | GU_TRANSFORM_2D, 2, 0, v);
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceGuSwapBuffers();
}

void hal_video_render_pause_dialog(int sel_yes) {
    sceDisplayWaitVblankStart();
    pspDebugScreenInit();
    pspDebugScreenSetXY(18, 12);
    pspDebugScreenSetTextColor(0xFFFFFFFF);
    pspDebugScreenPrintf("VOLTAR AO MENU PRINCIPAL?");
    pspDebugScreenSetXY(22, 14);
    pspDebugScreenSetTextColor(sel_yes ? 0xFF0000FF : 0xFFAAAAAA);
    pspDebugScreenPrintf(sel_yes ? "> SIM" : "  SIM");
    pspDebugScreenSetXY(30, 14);
    pspDebugScreenSetTextColor(!sel_yes ? 0xFF0000FF : 0xFFAAAAAA);
    pspDebugScreenPrintf(!sel_yes ? "> NAO" : "  NAO");
}
