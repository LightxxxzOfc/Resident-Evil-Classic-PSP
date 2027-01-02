#include <pspkernel.h>
#include "host_asm.h"
void MIPS32R2_MakeCodeVisible(void *addr, unsigned int len) {
    (void)addr; (void)len;
    sceKernelDcacheWritebackInvalidateAll();
    sceKernelIcacheInvalidateAll();
}
