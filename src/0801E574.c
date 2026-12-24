#include "ffta.h"

typedef struct {
    u8 unknown_00[0x1C];
    u8 first;
    u8 second;
} State0801E574;

extern State0801E574 g_state_02007F40;

/* Complete [0x0801E574, 0x0801E580): 12 bytes, 4 instructions. */
void func_0801E574(u8 first, u8 second)
{
    g_state_02007F40.first = first;
    g_state_02007F40.second = second;
}
