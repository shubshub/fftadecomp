#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x081164C8, 0x081164DC): 20 bytes, 9 instructions. */
u8 func_081164C8(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
