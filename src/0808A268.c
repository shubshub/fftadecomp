#include "ffta.h"

/* The 0x4C-byte window entry of data_030009E0.  Bytes 2 and 3 are cleared
 * bit-field by bit-field (0x0808A2CE-0x0808A2E2, 0x0808A2EA-0x0808A2FC).
 * src/0803BAE8.c has mode and visible; src/0808AC34.c has hidden and the
 * three bits after it, which choose the planes it draws. */
typedef struct {
    u8 state;
    u8 unknown_01;
    u8 mode : 3;
    u8 unknown_02_3 : 1;
    u8 unknown_02_4 : 3;
    u8 visible : 1;
    u8 hidden : 1;
    u8 plane_mode : 3;
    u8 kind : 4;
    u8 tile_low;
    u8 tile_high;
    u8 unknown_06[6];
    u16 tile_offset;
    u8 unknown_0E[2];
    u16 *first_destination;
    u16 *second_destination;
    u16 *first_source;
    u16 *second_source;
    u16 *first_buffer;
    u16 *second_buffer;
    u8 source_stride;
    u8 source_rows;
    u8 unknown_2A[6];
    s8 left;
    s8 top;
    s8 right;
    s8 bottom;
    s8 x;
    s8 y;
    s8 width;
    s8 height;
    u8 unknown_38[0x14];
} Window0808A268;

extern Window0808A268 data_030009E0[];
/* The BIOS CpuSet call (`swi 0x0B; bx lr`). */
extern void func_0814186C(const void *source, void *destination, u32 control);

/* Complete target: [0x0808A268, 0x0808A422), 442 bytes, 215 instructions.
 *
 * Sets up one window entry, clears its source planes (windows 2 and up) and
 * its save buffers, and returns the entry. */
Window0808A268 *func_0808A268(s32 index, u8 kind, u16 *first_destination,
    u16 *second_destination, u16 *first_source, u16 *second_source,
    u16 *first_buffer, u16 *second_buffer, u8 left, u8 top, u8 columns,
    u8 rows, u8 x, u8 y, u8 width, u8 height, u8 source_stride,
    u8 source_rows)
{
    u16 first_zero;
    u16 second_zero;

    data_030009E0[index].state = 0;
    data_030009E0[index].mode = 0;
    data_030009E0[index].unknown_02_3 = 0;
    data_030009E0[index].unknown_02_4 = 0;
    data_030009E0[index].tile_low = 0;
    data_030009E0[index].tile_high = 0;
    data_030009E0[index].plane_mode = 0;
    data_030009E0[index].kind = kind;
    data_030009E0[index].first_destination = first_destination;
    data_030009E0[index].second_destination = second_destination;
    data_030009E0[index].first_source = first_source;
    data_030009E0[index].second_source = second_source;
    data_030009E0[index].first_buffer = first_buffer;
    data_030009E0[index].second_buffer = second_buffer;
    data_030009E0[index].left = left;
    data_030009E0[index].top = top;
    data_030009E0[index].right = left + columns;
    data_030009E0[index].bottom = top + rows;
    data_030009E0[index].x = x;
    data_030009E0[index].y = y;
    data_030009E0[index].width = width;
    data_030009E0[index].height = height;
    data_030009E0[index].source_stride = source_stride;
    data_030009E0[index].source_rows = source_rows;

    /* Four of the SDK's CpuFill16(0, ...).  The first pair reads its zero from
     * sp+0 and then sp+2 (0x0808A394, 0x0808A3B2), the second pair from sp+2
     * and then sp+0 (0x0808A3E4, 0x0808A402), as in src/0808A604.c. */
    if (index > 1) {
        first_zero = 0;
        func_0814186C(&first_zero, second_source,
            ((source_stride * source_rows) & 0x1FFFFF) | 0x01000000);
        second_zero = 0;
        func_0814186C(&second_zero, first_source,
            ((source_stride * source_rows) & 0x1FFFFF) | 0x01000000);
    }

    /* Both paths return the entry, which the ROM keeps in r8 from 0x0808A2C8
     * to the shared `mov r0, r8` at 0x0808A410. */
    if (second_buffer != 0) {
        data_030009E0[index].tile_offset =
            data_030009E0[index].left + data_030009E0[index].top * 32;
        second_zero = 0;
        func_0814186C(&second_zero, second_buffer,
            ((columns * rows) & 0x1FFFFF) | 0x01000000);
        first_zero = 0;
        func_0814186C(&first_zero, first_buffer,
            ((columns * rows) & 0x1FFFFF) | 0x01000000);
        return &data_030009E0[index];
    }

    data_030009E0[index].tile_offset = 0;
    return &data_030009E0[index];
}
