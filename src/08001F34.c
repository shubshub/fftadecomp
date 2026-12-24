#include "ffta.h"

/* 0x08001F34 .. 0x08001FEC: 184 bytes. */
extern u8 data_03000028;
extern u8 data_03000030[][1024];
extern u32 *data_03000020[];

extern u32 *func_080014C8(const void *source, s32 x, s32 y,
                         u32 flags, u32 value, u8 mode,
                         const void *transform, u8 *entries,
                         u32 capacity, u32 *output);

void func_08001F34(const void *source, s32 x, s32 y, u8 obj_mode,
                   u8 mosaic, u8 color_256, u8 flip_x, u8 flip_y,
                   u32 value, u8 mode, const void *transform)
{
    u8 *entries = data_03000030[data_03000028];
    u32 *output = data_03000020[data_03000028];
    u32 flags = obj_mode << 10;

    if (mosaic)
        flags |= 0x1000;
    if (color_256)
        flags |= 0x2000;
    if (flip_x)
        flags |= 0x10000000;
    if (flip_y)
        flags |= 0x20000000;

    data_03000020[data_03000028] = func_080014C8(source, x, y, flags,
        value, mode, transform, entries, 128, output);
}
