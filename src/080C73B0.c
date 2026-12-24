#include "ffta.h"

typedef struct {
    u8 unknown_00[0xAE];
    u8 flags;
} State080C73B0;

extern State080C73B0 data_02015738;

/* Complete [0x080C73B0, 0x080C73C4): 20 bytes, 7 instructions. */
void func_080C73B0(void)
{
    data_02015738.flags |= 0x10;
}
