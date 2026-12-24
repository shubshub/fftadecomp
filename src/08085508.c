#include "ffta.h"

extern u32 func_080876F4(u32 index, u16 entry, s32 mode);

/* Complete [0x08085508, 0x08085516): 14 bytes, 6 instructions. */
void func_08085508(u32 index, u16 entry, s32 mode)
{
    func_080876F4(index, entry, mode);
}
