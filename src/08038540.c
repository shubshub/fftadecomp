#include "ffta.h"

/* The 64-entry table of src/08038524.c and src/08038564.c. */
typedef struct {
    u8 value;
    u8 unknown_01;
    u16 count;
} SlotEntry;

typedef struct {
    u8 unknown_00[0x2B08];
    SlotEntry entries[64];
} EntryState;

extern EntryState g_state_02000000;

/* Complete [0x08038540, 0x08038564): 36 bytes, 12 instructions. */
void func_08038540(u16 index)
{
    g_state_02000000.entries[index].value = 0;
    g_state_02000000.entries[index].count = 0;
}
