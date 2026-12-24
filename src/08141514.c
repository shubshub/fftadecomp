#include "ffta.h"

extern u8 data_020084D8;

/* Complete [0x08141514, 0x08141520): 12 bytes, 3 instructions. */
void func_08141514(u8 value)
{
    data_020084D8 = value;
}
