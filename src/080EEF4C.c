#include "ffta.h"

extern u32 func_08005BB0(const void *object);

/* Complete [0x080EEF4C, 0x080EEF60): 20 bytes, 9 instructions. */
u8 func_080EEF4C(const void *object)
{
    if (func_08005BB0(object) != 0)
        return 1;
    return 0;
}
