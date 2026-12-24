#include "ffta.h"

/* Complete target: [0x0803FF9C, 0x0804018C), 496 bytes, 207 instructions.
 * Redraws one row of a menu: clears its text tiles, writes its
 * marker tiles and prints its text, in style 1 when the item's flags are 0. */

typedef struct {
    u16 unknown_00;
    u16 flags;
    u8 unknown_04[4];
    const u8 *text;
    u8 unknown_0C[8];
} MenuItem;

typedef struct {
    u8 unknown_00[8];
    u8 flags;
    u8 unknown_09[0xF];
    MenuItem *items;
} MenuData;

typedef struct {
    u8 unknown_00[0x20];
} MenuList;

typedef struct {
    u8 unknown_00[0x10];
    u8 *tiles;
    u8 unknown_14[0x1C];
    u16 window;
    u8 unknown_32[0x16];
    MenuData *data;
    u8 unknown_4C[0x2C];
    MenuList list;
    u8 unknown_98[0x30];
    MenuData *choices;
} MenuSlot;

typedef struct {
    u8 unknown_000[0x954];
    MenuSlot slots[3];
    u8 unknown_BB8[0x94];
    u8 text_state[1];
} MenuState;

typedef struct {
    u8 unknown_00[0x1C];
    u16 *second_plane;
    u8 unknown_20[0x16];
    s8 plane_stride;
    u8 unknown_37[0x12];
    s8 field_49;
    s8 width;
    s8 height;
} Window;

extern MenuState *g_state_03002810;
extern Window data_030009E0[];
extern u16 func_08017B68(MenuList *list, s8 row);
extern u16 func_08037F40(const MenuList *list, s8 row, u16 stride);
extern void func_08015110(void *context, void *tiles, const void *text,
                          u32 style, u32 spacing);
extern void func_08141868(const void *source, void *destination, u32 control);

static inline u16 menu_flag(const MenuData *data, u16 mask)
{
    return data->flags & mask;
}

/* Writes the two marker tiles beside the row: at the left edge of the window,
 * or past its width when flag 8 is set.
 * The ROM ands 0x80 into a copy of the flag byte
 * (0x0804003C-0x08040042) and 8 into the byte itself
 * (0x08040048-0x0804004A): the first result reaches its test as a byte,
 * here the parameter, the second as the helper returns it. */
static inline void draw_row_marker(const MenuData *data, u16 window,
                                   u16 selected, u8 enabled)
{
    u16 *cell;

    /* height >> 1 is the number of rows the window shows.  It is 0 only for a
     * menu without items, and then no row is drawn (func_08017B50 returns 0,
     * func_08017A90 refuses to scroll). */
    if (enabled) {
        if (menu_flag(data, 8)) {
            cell = data_030009E0[window].second_plane
                + (data_030009E0[window].width + 1)
                + data_030009E0[window].plane_stride
                    * (data_030009E0[window].field_49 + 1)
                + (data_030009E0[window].plane_stride << 1)
                    * (selected % (data_030009E0[window].height >> 1));
            cell[0] = 0xD00B;
            cell[data_030009E0[window].plane_stride] = 0xD00C;
        } else {
            cell = data_030009E0[window].second_plane
                + data_030009E0[window].plane_stride
                    * (data_030009E0[window].field_49 + 1)
                + (data_030009E0[window].plane_stride << 1)
                    * (selected % (data_030009E0[window].height >> 1));
            cell[0] = 0xD00B;
            cell[data_030009E0[window].plane_stride] = 0xD00C;
        }
    }
}

void func_0803FF9C(u32 index, s8 row, MenuList *list)
{
    u8 *tiles;
    MenuData *choices = g_state_03002810->slots[index].choices;
    u16 window = g_state_03002810->slots[index].window;
    u16 width = data_030009E0[window].width;
    u32 clear;
    u16 selected;
    u16 offset;
    const u8 *text;

    offset = func_08037F40(&g_state_03002810->slots[index].list, row, width);
    tiles = g_state_03002810->slots[index].tiles + offset * 0x20;
    clear = 0;
    func_08141868(&clear, tiles, (width * 16) | 0x01000000);
    selected = func_08017B68(&g_state_03002810->slots[index].list, row);

    draw_row_marker(g_state_03002810->slots[index].data, window, selected,
                    menu_flag(g_state_03002810->slots[index].data, 0x80));

    text = choices->items[selected].text;
    if (choices->items[selected].flags == 0)
        func_08015110(g_state_03002810->text_state, tiles, text, 1, 1);
    else
        func_08015110(g_state_03002810->text_state, tiles, text, 0, 1);
}
