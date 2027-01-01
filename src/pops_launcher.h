#ifndef POPS_LAUNCHER_H
#define POPS_LAUNCHER_H

#include <stddef.h>

/* game_slot: 0 = RE1, 1 = RE2 Leon, 2 = RE2 Claire, 3 = RE3 */
int pops_launch_game(int game_slot, char* status_msg, size_t msg_size);

#endif
