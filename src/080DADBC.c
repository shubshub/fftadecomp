#include "ffta.h"

extern u16 func_08005BAC(const void *task);
extern u32 func_08005BB0(const void *task);

/* Complete [0x080DADBC, 0x080DADE8): 44 bytes, 17 instructions. */
u8 func_080DADBC(const void *task)
{
    if (func_08005BAC(task) > 0x101)
        return 1;
    if (func_08005BB0(task) != 0)
        return 1;
    return 0;
}
