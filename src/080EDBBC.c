#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x080EDBBC, 0x080EDBD0): 20 bytes, 9 instructions. */
u8 func_080EDBBC(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
