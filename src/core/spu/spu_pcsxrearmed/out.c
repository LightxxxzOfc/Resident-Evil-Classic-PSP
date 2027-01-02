#include "out.h"
#include "spu_config.h"
static struct out_driver out_drivers[4];
struct out_driver *out_current;
static int driver_count;
#define REGISTER_DRIVER(d) { extern void out_register_##d(struct out_driver *drv); out_register_##d(&out_drivers[driver_count++]); }
void SetupSound(void) {
    int i;
    if (driver_count == 0) {
        if (spu_config.iDisabled) { REGISTER_DRIVER(none); }
        else { REGISTER_DRIVER(psp); REGISTER_DRIVER(none); }
    }
    for (i = 0; i < driver_count; i++) if (out_drivers[i].init() == 0) break;
    out_current = &out_drivers[i];
}
