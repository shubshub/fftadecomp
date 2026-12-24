#include "ffta.h"

/* Complete target: [0x0803D034, 0x0803D094), 96 bytes, 40 instructions.
 * f0b581b0061c0f1c13480024311c0e2204f112fc8c2080003518b56100943c700e480068
 * 4068447f002c0ed0a01e042804d86846211c2a1cfff79efe6846211c2a1c0123fff73eff
 * 38700098306001b0f0bc02bc08470000c418390810280003
 *
 * Builds the list of a group without its record rows: the header from the
 * template at 0x083918C4, then the group's own rows (src/0803CDAC.c) and its
 * item rows (src/0803CEF8.c).  *result is the number of item rows.
 */
typedef struct {
    u16 index;
    u16 category;
    u16 order;
    u16 unknown_06;
    const void *label;
    u16 value;
    u8 kind;
    u8 quantity;
    u16 id;
    u8 ordinal;
    u8 unknown_13;
} MenuEntry;

/* The header as src/0803D320.c lays it out. */
typedef struct {
    s32 count;
    const void *table;
    u8 unknown_08[4];
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u16 field_10;
    u8 field_12;
    u8 unknown_13;
    u16 field_14;
    u8 field_16;
    u8 field_17;
    MenuEntry *rows;
} ListHeader;

typedef struct {
    s32 count;
    u8 unknown_04[0x14];
    MenuEntry *rows;
    u8 unknown_1C[0x214];
    MenuEntry storage[1];
} MenuList;

typedef struct {
    u8 unknown_00[0x1D];
    u8 group;
} ItemPanel;

typedef struct {
    u32 unknown_00;
    ItemPanel *panel;
} MenuState;

extern MenuState *g_state_03002810;
extern const ListHeader data_083918C4;
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_0803CDAC(s32 *count, s32 group, MenuEntry *entries);
extern s32 func_0803CEF8(s32 *count, s32 group, MenuEntry *entries, u8 category);

/* Load a list's header from its ROM template, point its rows at the storage
 * behind the header and set the first row count.  The count is an argument:
 * the ROM loads it (movs r4, #0 at 0x0803D03E) before the copy and stores it
 * after (0x0803D050). */
static inline MenuEntry *start_list(MenuList *list, const ListHeader *template,
                                    s32 *count, s32 first)
{
    func_0814186C(template, list, sizeof(ListHeader) / 2);
    list->rows = list->storage;
    *count = first;
    return list->rows;
}

s32 func_0803D034(MenuList *list, u8 *result)
{
    s32 count;
    MenuEntry *entries;
    s32 group;

    entries = start_list(list, &data_083918C4, &count, 0);
    *result = 0;
    group = g_state_03002810->panel->group;
    if (group) {
        if ((u32)(group - 2) <= 4)
            func_0803CDAC(&count, group, entries);
        *result = func_0803CEF8(&count, group, entries, 1);
    }
    list->count = count;
    return count;
}
