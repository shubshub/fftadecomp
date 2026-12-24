#include "ffta.h"

/* Complete [0x08011108, 0x0801110E): 6 bytes, 3 instructions. */
void func_08011108(u8 *object, u8 value)
{
    object[0x26] = value;
}
