#include "ffta.h"

extern u8 data_030027A4;

/* Complete [0x08031720, 0x0803172C): 12 bytes, 4 instructions. */
void func_08031720(void)
{
    data_030027A4 = 0xFD;
}
