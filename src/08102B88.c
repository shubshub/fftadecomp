#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x08102B88, 0x08102B9C): 20 bytes, 9 instructions. */
u8 func_08102B88(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
