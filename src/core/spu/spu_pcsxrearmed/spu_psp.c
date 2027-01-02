#include "out.h"
#include "../../../hal_audio.h"
#include <stdint.h>
static int psp_snd_init(void) { return 0; }
static void psp_snd_finish(void) {}
static int psp_snd_busy(void) { return 0; }
static void psp_snd_feed(void *buf, int bytes) {
    if (!buf || bytes <= 0) return;
    int samples = bytes / 4;
    const int16_t *ptr = (const int16_t *)buf;
    while (samples > 0) {
        int chunk = (samples > AUDIO_BUFFER_SAMPLES) ? AUDIO_BUFFER_SAMPLES : samples;
        hal_audio_push_samples(ptr, chunk);
        ptr += chunk * 2;
        samples -= chunk;
    }
}
void out_register_psp(struct out_driver *drv) {
    drv->name = "psp"; drv->init = psp_snd_init;
    drv->finish = psp_snd_finish; drv->busy = psp_snd_busy; drv->feed = psp_snd_feed;
}
