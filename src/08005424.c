#include "ffta.h"

/* Complete [0x08005424, 0x0800543C): 24 bytes, 12 instructions. */
u32 func_08005424(const u8 *bytes)
{
    u32 value = (u32)bytes[0] << 24;
    value |= (u32)bytes[1] << 16;
    value |= (u32)bytes[2] << 8;
    value |= (u32)bytes[3];
    return value;
}
