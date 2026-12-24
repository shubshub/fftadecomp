#include "ffta.h"

typedef struct {
    u8 unknown_00;
    u8 kind;
    u8 unknown_02;
    u8 variant;
} Record0812F3B0;

typedef struct {
    u8 unknown_00[0x28];
    u8 cursor;
    u8 unknown_29[3];
    const u8 *entry;
    const Record0812F3B0 *record;
} State0812F3B0;

extern const Record0812F3B0 data_08553E70[];

/* Complete [0x0812F3B0, 0x0812F3CC): 28 bytes, 12 instructions. */
void func_0812F3B0(State0812F3B0 *state, u8 index)
{
    state->cursor = index;
    state->record = &data_08553E70[state->entry[state->cursor]];
}
