#include "ffta.h"

typedef struct {
    u8 unknown_00[0xD0];
    u32 flags;
} FlagState;

extern FlagState *data_0200F4A8;

/* Complete [0x08096D94, 0x08096DB4): 32 bytes, 11 instructions. */
void func_08096D94(void)
{
    data_0200F4A8->flags &= ~0x800;
    data_0200F4A8->flags |= 0x1000;
}
