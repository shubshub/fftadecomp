#include "ffta.h"

typedef struct {
    u8 unknown_00[0xD0];
    u16 counters[3];
} Unit0809F968;

typedef struct {
    Unit0809F968 *unit;
} Entry0809F968;

extern s32 func_08099CDC(void *context, Entry0809F968 **entries);
extern u8 func_0812E4A8(const void *unit);

/* Complete [0x0809F968, 0x0809F9A6): 62 bytes, 29 instructions. */
void func_0809F968(void *context)
{
    Entry0809F968 *entries[13];
    s32 count = func_08099CDC(context, entries);
    s32 i;

    for (i = 0; i < count; i++) {
        Unit0809F968 *unit = entries[i]->unit;

        if (func_0812E4A8(unit) == 0) {
            unit->counters[0] = 0;
            unit->counters[2] = 0;
        }
    }
}
