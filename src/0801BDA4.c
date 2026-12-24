#include "ffta.h"

typedef struct {
    u8 unknown_00[0x3A];
    u16 speed;
} State0801BDA4;

extern State0801BDA4 g_state_02007F40;

/* Complete [0x0801BDA4, 0x0801BDB0): 12 bytes, 3 instructions. */
void func_0801BDA4(u16 speed)
{
    g_state_02007F40.speed = speed;
}
