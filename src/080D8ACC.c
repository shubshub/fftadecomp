#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x080D8ACC, 0x080D8AE0): 20 bytes, 9 instructions. */
u8 func_080D8ACC(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
