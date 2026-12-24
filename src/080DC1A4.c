#include "ffta.h"

extern u8 func_080DB944(u32 selector, u32 value);

/* Complete [0x080DC1A4, 0x080DC1B6): 18 bytes, 8 instructions. */
u8 func_080DC1A4(void)
{
    return func_080DB944(0, 0);
}
