#include "ffta.h"

typedef struct {
    u8 unknown_00[0x18];
    u16 *first_tiles;
    u16 *second_tiles;
    u8 unknown_20[8];
    u8 width;
    u8 unknown_29[0x23];
} Tilemap0808B758;

extern Tilemap0808B758 data_030009E0[];

/* Complete [0x0808B758, 0x0808B768): 16 bytes, 5 instructions. */
Tilemap0808B758 *func_0808B758(u32 index)
{
    return &data_030009E0[index];
}
