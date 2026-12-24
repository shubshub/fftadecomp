#include "ffta.h"

typedef struct {
    u8 unknown_00[0xD0];
    u32 flags;
} State08096DCC;

extern State08096DCC *data_0200F4A8;

/* Complete [0x08096DCC, 0x08096DE4): 24 bytes, 8 instructions. */
void func_08096DCC(void)
{
    data_0200F4A8->flags &= ~0x8800;
}
