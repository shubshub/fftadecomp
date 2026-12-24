#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x080FDE9C, 0x080FDEB0): 20 bytes, 9 instructions. */
u8 func_080FDE9C(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
