#include "ffta.h"

/* Complete [0x08057CC0, 0x08057CDC): 28 bytes, 11 instructions. */
u8 func_08057CC0(const u8 *object)
{
    return object[0x103] + object[0x102] * 2;
}
