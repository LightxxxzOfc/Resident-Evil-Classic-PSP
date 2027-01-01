#include <pspkernel.h>
#include <pspaudio.h>
#include <string.h>
#include "out.h"

static int psp_audio_ch = -1;
static short __attribute__((aligned(64))) psp_snd_buf[1024 * 2];

static int pspsnd_init(void) {
    psp_audio_ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, 1024, PSP_AUDIO_FORMAT_STEREO);
    return (psp_audio_ch >= 0) ? 0 : -1;
}

static void pspsnd_finish(void) {
    if (psp_audio_ch >= 0) {
        sceAudioChRelease(psp_audio_ch);
        psp_audio_ch = -1;
    }
}

static int pspsnd_busy(void) {
    if (psp_audio_ch < 0) return 0;
    return (sceAudioGetChannelRestLen(psp_audio_ch) > 1024) ? 1 : 0;
}

static void pspsnd_feed(void *data, int bytes) {
    if (psp_audio_ch < 0 || !data || bytes <= 0) return;
    int samples = bytes / 4; // stereo 16-bit = 4 bytes per frame
    const short *src = (const short *)data;
    while (samples > 0) {
        int chunk = (samples > 1024) ? 1024 : samples;
        memset(psp_snd_buf, 0, sizeof(psp_snd_buf));
        memcpy(psp_snd_buf, src, chunk * 4);
        sceAudioOutputBlocking(psp_audio_ch, PSP_AUDIO_VOLUME_MAX, psp_snd_buf);
        src += chunk * 2;
        samples -= chunk;
    }
}

void out_register_none(struct out_driver *drv) {
    drv->name = "psp";
    drv->init = pspsnd_init;
    drv->finish = pspsnd_finish;
    drv->busy = pspsnd_busy;
    drv->feed = pspsnd_feed;
}
