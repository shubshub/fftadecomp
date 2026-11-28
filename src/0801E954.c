#include "ffta.h"

// 0x0801E954..0x0801EC28: 724 target bytes, including literal pool.

typedef struct {
    s16 x;
    s16 height;
    s16 z;
    s16 unknown_06;
} Position0801E954;

struct PackedEntry0801E954 {
    u32 layout;
    u16 unknown_04;
} __attribute__((packed));

/* One entry per OBJ shape (square, horizontal, vertical) and size (0-3):
 * data_08149964 holds the GBA OBJ dimensions in pixels (8x8 ... 64x64,
 * 16x8 ... 64x32, 8x16 ... 32x64), data_08149934 their log2 in tiles. */
typedef struct {
    u8 x;
    u8 z;
    u8 unknown_02;
    u8 unknown_03;
} Extent0801E954;

extern u8 data_0200F1D0;
extern Position0801E954 data_0200F1A0[3];
extern Position0801E954 data_0200F1B8[3];
extern const Extent0801E954 data_08149934[3][4];
extern const Extent0801E954 data_08149964[3][4];
extern void (*g_callbacks_0836D4B8[])(void *destination, u32 size);
extern void func_0801C918(s16 first, s16 second, s16 third, s16 *first_output,
                          s16 *second_output, s16 *third_output);
extern u8 func_0801CC7C(u8 column, u8 row);
extern u8 func_0801CC18(u8 column, u8 row);
extern u8 func_0801E710(s16 x, s16 z, s16 height, u8 minimum, u8 width, u8 depth);

u8 func_0801E954(s16 first, s16 second, s16 third, s16 fourth, s16 fifth,
                 const void *data, u8 flip_x, u8 flip_z)
{
    const struct PackedEntry0801E954 *entry = data;
    s16 out_x, out_z, out_height;
    u8 width, depth;
    u8 pixel_width, pixel_depth;
    u32 layout, shape, size;
    s16 offset;
    s16 x, z;

    func_0801C918(first, second, third, &out_x, &out_z, &out_height);
    /* layout is an OAM attribute pair, attr0 | attr1 << 16: the shape is
     * attr0 bits 14-15, the size attr1 bits 14-15, and the offsets are the
     * signed 9-bit X of attr1 and the signed 8-bit Y of attr0. */
    layout = entry->layout;
    size = layout >> 30;
    shape = (layout & 0xC000) >> 14;
    width = data_08149934[shape][size].x;
    depth = data_08149934[shape][size].z;
    pixel_width = data_08149964[shape][size].x;
    pixel_depth = data_08149964[shape][size].z;
    offset = (layout >> 16) & 0x1FF;
    if (offset & 0x100)
        offset |= 0xFF00;
    if (flip_x)
        x = out_x - offset - pixel_width;
    else
        x = offset + out_x;
    /* Read again: the ROM reloads the four bytes (0x0801EA28); reusing
     * layout compiles 12 bytes shorter. */
    offset = entry->layout & 0xFF;
    if (offset & 0x80)
        offset |= 0xFF80;
    if (flip_z)
        z = out_z - offset - pixel_depth;
    else
        z = offset + out_z;
    x += fourth;
    z += fifth;

    {
        int column, row;

        g_callbacks_0836D4B8[0](data_0200F1A0, sizeof(data_0200F1A0));
        column = first >> 5;
        row = third >> 5;

        if (column - 1 >= 0 && func_0801CC7C(column - 1, row)) {
            data_0200F1A0[0].x = column - 1;
            data_0200F1A0[0].z = row;
            data_0200F1A0[0].height = func_0801CC18(data_0200F1A0[0].x, data_0200F1A0[0].z);
        }
        if (row - 1 >= 0 && func_0801CC7C(column, row - 1)) {
            data_0200F1A0[1].x = column;
            data_0200F1A0[1].z = row - 1;
            data_0200F1A0[1].height = func_0801CC18(data_0200F1A0[1].x, data_0200F1A0[1].z);
        }
        data_0200F1A0[2].x = column;
        data_0200F1A0[2].z = row;
        data_0200F1A0[2].height = func_0801CC18(data_0200F1A0[2].x, data_0200F1A0[2].z);
    }
    data_0200F1D0 = 0;

    {
        int column, row;
        u8 has_x, has_z;

        g_callbacks_0836D4B8[0](data_0200F1B8, sizeof(data_0200F1B8));
        column = first >> 5;
        row = third >> 5;

        has_x = 0;
        if (column + 1 <= 15 && func_0801CC7C(column + 1, row)) {
            data_0200F1B8[0].x = column + 1;
            data_0200F1B8[0].z = row;
            data_0200F1B8[0].height = func_0801CC18(data_0200F1B8[0].x, data_0200F1B8[0].z);
            has_x = 1;
        }
        has_z = 0;
        if (row + 1 <= 15 && func_0801CC7C(column, row + 1)) {
            data_0200F1B8[1].x = column;
            data_0200F1B8[1].z = row + 1;
            data_0200F1B8[1].height = func_0801CC18(data_0200F1B8[1].x, data_0200F1B8[1].z);
            has_z = 1;
        }
        if (has_x && has_z) {
            data_0200F1B8[2].x = column + 1;
            data_0200F1B8[2].z = row + 1;
            /* BUG: the diagonal cell's height is looked up at entry 1's
             * cell (column, row + 1): ldrb r0, [r4, #8]; ldrb r1, [r4, #0xc]
             * at 0x0801EBCC, where entry 2 sits at +0x10/+0x14.  So
             * func_0801E710's test of the high-side heights checks the cell
             * at (column, row + 1) twice and never the diagonal cell
             * (column + 1, row + 1).  No observable effect: that test (bgt
             * at 0x0801E8CE) and the fall-through after the low-side loop
             * both reach result + 1 at 0x0801E902, and the low-side exit
             * between them (bgt at 0x0801E8F8) is never taken for the
             * entries this function stores.  See docs/bugs/0801E954. */
#ifdef BUGFIX
            data_0200F1B8[2].height = func_0801CC18(data_0200F1B8[2].x, data_0200F1B8[2].z);
#else
            data_0200F1B8[2].height = func_0801CC18(data_0200F1B8[1].x, data_0200F1B8[1].z);
#endif
        }
    }

    return func_0801E710(x, z, out_height, second >> 4, width, depth);
}
