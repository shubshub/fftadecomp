#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x08115B20, 0x08115B34): 20 bytes, 9 instructions. */
u8 func_08115B20(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
