#include "ffta.h"

typedef struct {
    u8 unknown_00[0x18];
    u16 *first_plane;
    u16 *second_plane;
    u8 unknown_20[0x2C];
} TileRenderer;

extern const u16 data_0894FF88[];
extern const u16 data_0894FFC4[];
extern TileRenderer data_030009E0[];
extern void func_08035578(const u16 *source, u16 *destination, u32 count, u16 offset);

/* Complete [0x080748BC, 0x08074908): 76 bytes, 24 instructions. */
void func_080748BC(s32 enabled)
{
    if (enabled)
        func_08035578(data_0894FF88, data_030009E0[4].second_plane, 30, 0x15B);
    else
        func_08035578(data_0894FFC4, data_030009E0[4].second_plane, 30, 0x15B);
}
