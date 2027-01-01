#include <pspaudio.h>
#include <stdint.h>
#include "out.h"

static int psp_ch = -1;

static int psp_snd_init(void) {
    if (psp_ch < 0) {
        psp_ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 1024, PSP_AUDIO_FORMAT_STEREO);
    }
    return (psp_ch >= 0) ? 0 : -1;
}

static void psp_snd_finish(void) {
    if (psp_ch >= 0) {
        sceAudioChRelease(psp_ch);
        psp_ch = -1;
    }
}

static int psp_snd_busy(void) {
    return 0;
}

static void psp_snd_feed(void *data, int bytes) {
    if (psp_ch < 0 || !data || bytes <= 0) return;
    int samples = bytes / 4;
    if (samples > 0) {
        sceAudioSetChannelDataLen(psp_ch, samples);
        sceAudioOutputBlocking(psp_ch, PSP_AUDIO_VOLUME_MAX, data);
    }
}

void out_register_psp(struct out_driver *drv) {
    drv->name = "psp";
    drv->init = psp_snd_init;
    drv->finish = psp_snd_finish;
    drv->busy = psp_snd_busy;
    drv->feed = psp_snd_feed;
}
