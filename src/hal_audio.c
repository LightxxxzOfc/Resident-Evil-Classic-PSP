#include "hal_audio.h"
#include <pspkernel.h>
#include <pspaudio.h>
#include <string.h>

#define NBUF 16
static int16_t __attribute__((aligned(64))) q[NBUF][AUDIO_BUFFER_SAMPLES * 2];
static int16_t __attribute__((aligned(64))) out[2][AUDIO_BUFFER_SAMPLES * 2];
static volatile unsigned head, tail;
static volatile int run;
static SceUID th = -1;
static int ch = -1;

static int audio_thread(SceSize a, void* p) {
    int i = 0; (void)a; (void)p;
    while (run) {
        if (head != tail) { memcpy(out[i], q[tail % NBUF], sizeof(out[i])); tail++; }
        else memset(out[i], 0, sizeof(out[i]));
        sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, out[i]);
        i ^= 1;
    }
    return 0;
}

void hal_audio_init(void) {
    ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_BUFFER_SAMPLES, PSP_AUDIO_FORMAT_STEREO);
    if (ch < 0) return;
    head = tail = 0; run = 1;
    th = sceKernelCreateThread("gba_audio", audio_thread, 0x12, 0x2000, PSP_THREAD_ATTR_USER, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
}

void hal_audio_push_samples(const int16_t* s, int n) {
    if (th < 0 || !s) return;
    while (head - tail >= NBUF && run) sceKernelDelayThread(1000);
    if (n > AUDIO_BUFFER_SAMPLES) n = AUDIO_BUFFER_SAMPLES;
    int16_t* d = q[head % NBUF];
    memset(d, 0, sizeof(q[0]));
    memcpy(d, s, n * 4);
    head++;
}

void hal_audio_shutdown(void) {
    run = 0;
    if (th >= 0) { sceKernelWaitThreadEnd(th, NULL); sceKernelDeleteThread(th); th = -1; }
    if (ch >= 0) { sceAudioChRelease(ch); ch = -1; }
}
