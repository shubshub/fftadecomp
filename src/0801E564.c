#include "ffta.h"

typedef struct {
    u8 unknown_00[0x10];
    void *resource;
    u16 *first_tilemap;
    u16 *second_tilemap;
} LayerState0801E564;

extern LayerState0801E564 g_state_02007F40;

/* Complete [0x0801E564, 0x0801E574): 16 bytes, 5 instructions. */
void func_0801E564(void *resource, u16 *first_tilemap, u16 *second_tilemap)
{
    g_state_02007F40.resource = resource;
    g_state_02007F40.first_tilemap = first_tilemap;
    g_state_02007F40.second_tilemap = second_tilemap;
}
