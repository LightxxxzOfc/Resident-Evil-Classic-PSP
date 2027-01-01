#ifndef __PORT_PSP_H__
#define __PORT_PSP_H__

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

struct ps1_controller {
	uint8_t id;
	uint8_t joy_right_ax0;
	uint8_t joy_right_ax1;
	uint8_t joy_left_ax0;
	uint8_t joy_left_ax1;
	uint8_t Vib[2];
	uint8_t VibF[2];
	uint8_t pad_mode;
	uint8_t pad_controllertype;
	uint8_t configmode;
};
extern struct ps1_controller player_controller[2];

extern int config_override_enabled;
extern int config_override_active;
void set_cdrom_name(const char *filepath);

extern unsigned short *SCREEN;
extern int SCREEN_WIDTH;
extern int SCREEN_HEIGHT;
extern char sstatesdir[];
extern char cheatsdir[];

void video_flip(void);
void video_clear(void);
void video_clear_cache(void);
void update_window_size(int w, int h, bool ntsc_fix);
void pad_update(void);
unsigned short pad_read(int num);
unsigned get_ticks(void);
void wait_ticks(unsigned s);
void port_printf(int x, int y, const char *text);
char *GetMemcardPath(int slot);
const char *bios_file_get(void);
void bios_file_set(const char *filename);
void check_spec_bios(void);
void update_memcards(int load_mcd);
void Rumble_Init(void);
void trigger_rumble(uint8_t low, uint8_t high);
int state_load(int slot);
int state_save(int slot);
int config_load(const char *diskname);
int config_save(const char *diskname);
int SelectGame(void);
int GameMenu(void);

static inline bool string_is_empty(const char *s) {
    return (!s || s[0] == '\0');
}

#ifdef __cplusplus
}
#endif

#endif
