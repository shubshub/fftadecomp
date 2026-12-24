#include "ffta.h"

extern u8 data_020084D8;

/* Complete [0x081414F0, 0x08141500): 16 bytes, 5 instructions. */
u8 func_081414F0(void)
{
    return data_020084D8 & 1;
}
