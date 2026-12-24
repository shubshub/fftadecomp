#include "ffta.h"

extern u32 data_03002BB0;
extern u8 *data_03002BB8;

/* Complete [0x08005408, 0x08005424): 28 bytes, 9 instructions. */
void func_08005408(u8 value)
{
    data_03002BB8[data_03002BB0++] = value;
}
