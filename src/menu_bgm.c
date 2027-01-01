#include "menu_bgm.h"
#include <pspkernel.h>
#include <pspaudio.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#define OUT_N 2048
#define RF 65536            /* frames no ring (potencia de 2) */
#define CHUNK 2048
#define EDGE 2048

static volatile int alive, want, playing, ch_open, sfx_type, sfx_pos, src_rate = 22050;
static volatile unsigned wr, rd;
static SceUID out_id = -1, read_id = -1;
static char base_path[192];
static int16_t ring[RF][2];
static int16_t __attribute__((aligned(64))) mix[2][OUT_N * 2];
static int16_t chunk[CHUNK * 2];

static SceUID open_wav(void) {
    const char* roots[4] = { base_path, "ms0:/PSP/GAME/ResidentEvilCollection", "ef0:/PSP/GAME/ResidentEvilCollection", "/sdcard/Download/ResidentEvilCollection" };
    char full[256];
    for (int i = 0; i < 4; i++) {
        snprintf(full, sizeof(full), "%s/audio/theme_re.wav", roots[i]);
        SceUID fd = sceIoOpen(full, PSP_O_RDONLY, 0777);
        if (fd >= 0) return fd;
    }
    return -1;
}

/* percorre os chunks RIFF; espera PCM 16-bit estereo */
static int parse_wav(SceUID fd, int* off, int* len) {
    uint8_t h[24];
    int pos = 12;
    while (1) {
        sceIoLseek(fd, pos, PSP_SEEK_SET);
        if (sceIoRead(fd, h, 16) < 8) return 0;
        uint32_t n = h[4] | (h[5] << 8) | (h[6] << 16) | ((uint32_t)h[7] << 24);
        if (!memcmp(h, "fmt ", 4)) {
            if (sceIoRead(fd, h + 16, 8) < 0) return 0;
            src_rate = h[12] | (h[13] << 8) | (h[14] << 16);
        } else if (!memcmp(h, "data", 4)) {
            *off = pos + 8; *len = (int)(n & ~3u);
            return *len > 0;
        }
        pos += 8 + n + (n & 1);
    }
}

static int reader_thread(SceSize a, void* p) {
    SceUID fd = -1; int off = 0, len = 0, pos = 0; (void)a; (void)p;
    while (alive) {
        if (!want && !playing) {
            if (fd >= 0) { sceIoClose(fd); fd = -1; wr = rd = 0; }
            sceKernelDelayThread(10000); continue;
        }
        if (fd < 0) {
            fd = open_wav();
            if (fd < 0 || !parse_wav(fd, &off, &len)) {
                if (fd >= 0) sceIoClose(fd);
                fd = -1; sceKernelDelayThread(100000); continue;
            }
            sceIoLseek(fd, off, PSP_SEEK_SET); pos = 0;
        }
        if (RF - (wr - rd) < CHUNK) { sceKernelDelayThread(10000); continue; }
        int n = len - pos;
        if (n > (int)sizeof(chunk)) n = sizeof(chunk);
        n = sceIoRead(fd, chunk, n) / 4;
        if (n <= 0) { sceIoLseek(fd, off, PSP_SEEK_SET); pos = 0; sceKernelDelayThread(5000); continue; }
        int f = pos / 4, total = len / 4;
        for (int i = 0; i < n; i++, f++) {
            int e = f < total - 1 - f ? f : total - 1 - f;
            int g = e < EDGE ? e : EDGE;
            ring[wr % RF][0] = (int16_t)(chunk[i * 2] * g / EDGE);
            ring[wr % RF][1] = (int16_t)(chunk[i * 2 + 1] * g / EDGE);
            wr++;
        }
        pos += n * 4;
        if (pos >= len) { sceIoLseek(fd, off, PSP_SEEK_SET); pos = 0; }
    }
    if (fd >= 0) sceIoClose(fd);
    return 0;
}

static int clamp16(int v) { return v > 32767 ? 32767 : (v < -32768 ? -32768 : v); }

static void mix_sfx(int16_t* o) {
    int type = sfx_type, p = sfx_pos, dur = type == 1 ? 6800 : 17600;
    if (!type) return;
    for (int i = 0; i < OUT_N; i++, p++) {
        if (p >= dur) { sfx_type = 0; break; }
        float t = p / 44100.0f, env = 1.0f - (float)p / dur;
        float atk = p < 220 ? p / 220.0f : 1.0f;
        env *= env * atk;
        float v = type == 1
            ? sinf(6.283185f * (p < 2500 ? 987.77f : 1318.51f) * t) * env * 8000.0f
            : (sinf(6.283185f * 587.33f * t) + 0.7f * sinf(6.283185f * 880.0f * t)) * env * 6500.0f;
        o[i * 2] = clamp16(o[i * 2] + (int)v);
        o[i * 2 + 1] = clamp16(o[i * 2 + 1] + (int)v);
    }
    sfx_pos = p;
}

static int output_thread(SceSize a, void* arg) {
    int ch = -1, idx = 0, gain = 0, primed = 0;   /* gain 0..32768 */
    uint32_t frac = 0; (void)a; (void)arg;
    while (alive) {
        if (want) playing = 1;
        if (!playing && !sfx_type) {
            if (ch >= 0) { sceAudioChRelease(ch); ch = -1; }
            ch_open = 0; primed = 0; frac = 0;
            sceKernelDelayThread(10000); continue;
        }
        if (ch < 0) {
            ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, OUT_N, PSP_AUDIO_FORMAT_STEREO);
            if (ch < 0) { sceKernelDelayThread(10000); continue; }
            ch_open = 1;
        }
        int16_t* o = mix[idx];
        uint32_t step = (uint32_t)(((uint64_t)src_rate << 16) / 44100);
        if (!primed && wr - rd >= 8192) primed = 1;
        for (int i = 0; i < OUT_N; i++) {
            int l = 0, r = 0;
            if (primed && wr - rd >= 2) {
                const int16_t* s0 = ring[rd % RF];
                const int16_t* s1 = ring[(rd + 1) % RF];
                int k = frac >> 2;
                l = s0[0] + (((s1[0] - s0[0]) * k) >> 14);
                r = s0[1] + (((s1[1] - s0[1]) * k) >> 14);
                frac += step; rd += frac >> 16; frac &= 0xFFFF;
                if (want) { if (gain < 32768) gain += 1; }
                else if (gain > 0) gain -= 2;
            } else if (!want) gain = 0;
            o[i * 2] = (int16_t)((l * gain) >> 15);
            o[i * 2 + 1] = (int16_t)((r * gain) >> 15);
        }
        if (!want && gain <= 0) { gain = 0; playing = 0; primed = 0; }
        mix_sfx(o);
        sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, o);
        idx ^= 1;
    }
    if (ch >= 0) sceAudioChRelease(ch);
    ch_open = 0;
    return 0;
}

void menu_bgm_init(void) {
    if (alive) return;
    if (!getcwd(base_path, sizeof(base_path))) base_path[0] = 0;
    alive = 1;
    read_id = sceKernelCreateThread("bgm_reader", reader_thread, 0x1C, 0x4000, PSP_THREAD_ATTR_USER, 0);
    if (read_id >= 0) sceKernelStartThread(read_id, 0, 0);
    out_id = sceKernelCreateThread("bgm_output", output_thread, 0x12, 0x4000, PSP_THREAD_ATTR_USER | PSP_THREAD_ATTR_VFPU, 0);
    if (out_id >= 0) sceKernelStartThread(out_id, 0, 0);
}
void menu_bgm_set_game(int game_idx) { (void)game_idx; want = 1; }
void menu_bgm_play_sfx(int id) { sfx_pos = 0; sfx_type = id; }
void menu_bgm_stop(void) {
    want = 0;
    for (int i = 0; i < 150 && (ch_open || playing); i++) sceKernelDelayThread(10000);
}
void menu_bgm_shutdown(void) {
    want = 0; alive = 0;
    if (out_id >= 0) { sceKernelWaitThreadEnd(out_id, NULL); out_id = -1; }
    if (read_id >= 0) { sceKernelWaitThreadEnd(read_id, NULL); read_id = -1; }
}
