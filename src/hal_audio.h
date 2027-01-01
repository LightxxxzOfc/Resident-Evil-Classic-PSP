#ifndef HAL_AUDIO_H
#define HAL_AUDIO_H

#include <stdint.h>

#define PSP_AUDIO_FREQ 44100
#define AUDIO_BUFFER_SAMPLES 512

void hal_audio_init(void);
void hal_audio_shutdown(void);
void hal_audio_push_samples(const int16_t* stereo_samples, int num_samples);

#endif
