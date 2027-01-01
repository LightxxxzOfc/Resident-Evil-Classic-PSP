#include <pspkernel.h>
#include <pspaudio.h>
#include <string.h>
#include "out.h"

#define RING_SAMPLES 8192
#define CHUNK_SAMPLES 512

static int psp_audio_ch = -1;
static SceUID psp_audio_thid = -1;
static volatile int psp_audio_run = 0;
static short __attribute__((aligned(64))) ring_buf[RING_SAMPLES * 2];
static volatile unsigned int ring_rd = 0;
static volatile unsigned int ring_wr = 0;

static int audio_thread(SceSize args, void *argp) {
    (void)args; (void)argp;
    short __attribute__((aligned(64))) out_chunk[CHUNK_SAMPLES * 2];
    while (psp_audio_run) {
        unsigned int avail = ring_wr - ring_rd;
        if (avail >= CHUNK_SAMPLES) {
            for (int i = 0; i < CHUNK_SAMPLES; i++) {
                unsigned int idx = (ring_rd + i) & (RING_SAMPLES - 1);
                out_chunk[i * 2]     = ring_buf[idx * 2];
                out_chunk[i * 2 + 1] = ring_buf[idx * 2 + 1];
            }
            ring_rd += CHUNK_SAMPLES;
            if (psp_audio_ch >= 0) {
                sceAudioOutputBlocking(psp_audio_ch, PSP_AUDIO_VOLUME_MAX, out_chunk);
            }
        } else {
            sceKernelDelayThread(2000);
        }
    }
    return 0;
}

static int pspsnd_init(void) {
    // Avoid leaking a channel/thread if the SPU backend is opened twice.
    if (psp_audio_ch >= 0 || psp_audio_thid >= 0 || psp_audio_run)
        return -1;

    ring_rd = ring_wr = 0;
    psp_audio_ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, CHUNK_SAMPLES, PSP_AUDIO_FORMAT_STEREO);
    if (psp_audio_ch < 0)
        return -1;

    psp_audio_thid = sceKernelCreateThread("psx_audio_thr", audio_thread, 0x12, 0x4000, 0, NULL);
    if (psp_audio_thid < 0) {
        sceAudioChRelease(psp_audio_ch);
        psp_audio_ch = -1;
        return -1;
    }

    psp_audio_run = 1;
    int start_result = sceKernelStartThread(psp_audio_thid, 0, NULL);
    if (start_result < 0) {
        psp_audio_run = 0;
        sceKernelDeleteThread(psp_audio_thid);
        psp_audio_thid = -1;
        sceAudioChRelease(psp_audio_ch);
        psp_audio_ch = -1;
        return -1;
    }

    return 0;
}

static void pspsnd_finish(void) {
    psp_audio_run = 0;
    if (psp_audio_thid >= 0) {
        sceKernelWaitThreadEnd(psp_audio_thid, NULL);
        sceKernelDeleteThread(psp_audio_thid);
        psp_audio_thid = -1;
    }
    if (psp_audio_ch >= 0) {
        sceAudioChRelease(psp_audio_ch);
        psp_audio_ch = -1;
    }
}

static int pspsnd_busy(void) {
    return 0; // Nunca bloqueia o loop do emulador
}

static void pspsnd_feed(void *data, int bytes) {
    if (!psp_audio_run || !data || bytes <= 0) return;
    int samples = bytes / 4;
    const short *src = (const short *)data;
    unsigned int space = RING_SAMPLES - (ring_wr - ring_rd);
    if ((unsigned int)samples > space) samples = (int)space;
    for (int i = 0; i < samples; i++) {
        unsigned int idx = (ring_wr + i) & (RING_SAMPLES - 1);
        ring_buf[idx * 2]     = src[i * 2];
        ring_buf[idx * 2 + 1] = src[i * 2 + 1];
    }
    ring_wr += (unsigned int)samples;
}

void out_register_none(struct out_driver *drv) {
    drv->name = "psp";
    drv->init = pspsnd_init;
    drv->finish = pspsnd_finish;
    drv->busy = pspsnd_busy;
    drv->feed = pspsnd_feed;
}
