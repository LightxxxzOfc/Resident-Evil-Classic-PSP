# Projeto: Castlevania Advance Collection (PSP)
- Alvo: PSP-1000 (32MB RAM), PSP-2000, PSP-3000, PSP Go (ef0:/ e ms0:/) e PPSSPP.
- Toolchain: pspdev (PSPSDK), User Mode (BUILD_PRX = 1), PSP_HEAP_SIZE_KB(20480).
- Vídeo: src/hal_video.h -> `hal_video_render_frame(const uint16_t* gba_framebuffer, int widescreen)` (240x160 RGB555).
- Áudio: src/hal_audio.h -> `hal_audio_push_samples(const int16_t* stereo_samples, int num_samples)` (44100 Hz Stereo).
- Controles: src/hal_input.h -> `hal_input_poll()` retorna máscara de botões GBA + atalhos PSP.
- Regra de ouro: Manter uso total de RAM abaixo de 22 MB para compatibilidade total com PSP-1000.
