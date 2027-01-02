#ifndef ASPECT_CFG_H
#define ASPECT_CFG_H
enum { ASPECT_16_9 = 0, ASPECT_4_3 = 1 };
void aspect_cfg_load(void);
void aspect_cfg_save(void);
int  aspect_cfg_get(void);
void aspect_cfg_toggle(void);
void aspect_cfg_set_locked(int locked);
int  aspect_cfg_is_locked(void);
const char* aspect_cfg_label(void);
#endif
