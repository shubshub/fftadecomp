#include "ffta.h"

typedef struct {
    u8 unknown_00[0x2C];
    u16 flags;
} State0801AE8C;

extern State0801AE8C g_state_02007F40;

/* Complete [0x0801AE8C, 0x0801AE9C): 16 bytes, 6 instructions. */
u32 func_0801AE8C(void)
{
    return (g_state_02007F40.flags >> 12) & 1;
}
