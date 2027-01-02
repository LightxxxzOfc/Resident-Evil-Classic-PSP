#ifndef HAL_VIDEO_H
#define HAL_VIDEO_H

#include <stdint.h>

void hal_video_init(void);
void hal_video_shutdown(void);
void hal_video_free_title(void);
void hal_video_render_warning(float alpha);
void hal_video_render_fan_disclaimer(float alpha);
void hal_video_render_title(int timer);
void hal_video_render_menu(int menu_idx, int active_game, int re2_sub_open, int re2_char_idx, float bg_fade, const char* status_msg);
void hal_video_render_trophies(int game, int selected);
void hal_video_render_credits(void);
void hal_video_render_detect(int progress, const char* mode_lbl, const char* eng_lbl);

void hal_video_init_psx_lut(void);
void hal_video_blit_psx_frame(const uint16_t* vram_rgb555, int width, int height);

void hal_video_blit_psx_frame_ex(const uint16_t* vram_rgb555, int width, int height, int aspect_4_3);
void hal_video_render_pause_dialog(int sel_yes);
#endif
