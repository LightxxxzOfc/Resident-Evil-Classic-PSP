#ifndef __PLUGIN_LIB_H__
#define __PLUGIN_LIB_H__

#include <stdint.h>
#include "psemu_plugin_defs.h"

enum {
    C_AUTO = 0,
    C_INGAME,
    C_BORDERLESS,
    C_MANUAL
};

enum {
    PGS_VRAM_TRANSFER_START = 0,
    PGS_VRAM_TRANSFER_END,
    PGS_PRIMITIVE_START,
    PGS_PRIMITIVE_END
};

struct rearmed_cbs {
    void (*pl_vout_open)(void);
    void (*pl_vout_set_mode)(int w, int h, int raw_w, int raw_h, int bpp);
    void (*pl_vout_flip)(const void *vram, int stride, int bgr24,
                         int x, int y, int w, int h, int dims_changed);
    void (*pl_vout_close)(void);
    void *(*mmap)(unsigned int size);
    void (*munmap)(void *ptr, unsigned int size);
    void (*pl_get_layer_pos)(int *x, int *y, int *w, int *h);
    int screen_centering_type;
    int screen_centering_x;
    int screen_centering_y;
    int screen_centering_h_adj;
    int frameskip;
    int fskip_advice;
    int fskip_force;
    int fskip_dirty;
    unsigned int *flips_per_sec, *cpu_usage;
    float vsps_cur;
    int flushtime;
    int gpu_neon_enh_enable;
    int gpu_neon_enh_no_main;
    int gpu_peops_odd_even_bit;
    int gpu_peops_screen_std;
    int gpu_unai_old_renderer;
    int gpu_unai_ilace_force;
    int gpu_unai_pixel_skip;
    int gpu_unai_lighting;
    int gpu_unai_fast_lighting;
    int gpu_unai_blending;
    int gpu_unai_dithering;
    int gpu_unai_scale_hires;
    int gpu_state_change;
    unsigned int gpu_hcnt;
    unsigned int gpu_frame_count;
    int mod_init;
    void *gles_display;
    void *gles_surface;
};

#endif
