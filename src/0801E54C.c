#include "ffta.h"

typedef struct {
    u8 first_layer;
    u8 second_layer;
} LayerState0801E54C;

extern LayerState0801E54C g_state_02007F40;

/* Complete [0x0801E54C, 0x0801E558): 12 bytes, 4 instructions. */
void func_0801E54C(u8 first_layer, u8 second_layer)
{
    g_state_02007F40.first_layer = first_layer;
    g_state_02007F40.second_layer = second_layer;
}
