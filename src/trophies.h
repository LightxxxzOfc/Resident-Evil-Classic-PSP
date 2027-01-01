#ifndef TROPHIES_H
#define TROPHIES_H

#include <stdint.h>
#include <stddef.h>

#define TROPHY_GAMES 3
#define TROPHY_MAX   16

typedef struct {
    uint16_t year, month, day, hour, minute, second;
    uint16_t unlocked, pad;
} TrophyStamp;

void trophies_load(void);
int  trophies_count(int game);
int  trophies_unlocked_count(int game);
const char* trophies_title(int game, int idx);
const char* trophies_desc(int game, int idx);
const TrophyStamp* trophies_stamp(int game, int idx);

void trophies_session_start(int game, const uint8_t* wram, size_t wram_size,
                            const uint8_t* rom, size_t rom_size);
void trophies_frame(void);
void trophies_unlock(int game, int idx);

#endif
