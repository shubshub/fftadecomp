#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x080E05BC, 0x080E05D0): 20 bytes, 9 instructions. */
u8 func_080E05BC(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
