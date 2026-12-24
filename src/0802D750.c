#include "ffta.h"

typedef struct {
    u8 unknown_00[0xB5];
    u8 unknown_B5;
} State0802D750;

extern State0802D750 g_state_020020D0;

/* Complete [0x0802D750, 0x0802D764): 20 bytes, 7 instructions. */
void func_0802D750(void)
{
    g_state_020020D0.unknown_B5 ^= 1;
}
