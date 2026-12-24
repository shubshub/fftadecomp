#include "ffta.h"

typedef struct {
    u8 unknown_00[0x1E];
    u16 fill_tile;
} State0801E580;

extern State0801E580 g_state_02007F40;

/* Complete [0x0801E580, 0x0801E58C): 12 bytes, 3 instructions. */
void func_0801E580(u16 fill_tile)
{
    g_state_02007F40.fill_tile = fill_tile;
}
