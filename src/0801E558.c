#include "ffta.h"

typedef struct {
    u8 unknown_00[2];
    u8 first_mode;
    u8 second_mode;
} LayerState0801E558;

extern LayerState0801E558 g_state_02007F40;

/* Complete [0x0801E558, 0x0801E564): 12 bytes, 4 instructions. */
void func_0801E558(u8 first_mode, u8 second_mode)
{
    g_state_02007F40.first_mode = first_mode;
    g_state_02007F40.second_mode = second_mode;
}
