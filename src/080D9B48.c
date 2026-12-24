#include "ffta.h"

extern u32 func_08005BB0(const void *task);

/* Complete [0x080D9B48, 0x080D9B58): 16 bytes, 7 instructions. */
u32 func_080D9B48(const void *task)
{
    return func_08005BB0(task) != 0;
}
