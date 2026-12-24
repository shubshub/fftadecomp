#include "ffta.h"

/* Complete [0x08011110, 0x08011116): 6 bytes, 3 instructions. */
void func_08011110(u8 *object, u8 value)
{
    object[0x27] = value;
}
