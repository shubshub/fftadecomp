#include "ffta.h"

/* Target: complete [0x08146BB0, 0x08146C8C), 220 bytes. */
typedef struct {
    u16 interval_index;
    u16 interval_count;
    const u16 *intervals;
    u16 length;
    u16 remaining;
    u16 fixed_interval;
    u16 timer;
    const u8 *colors;
    u16 color_offset;
} Rotation;

typedef struct {
    u16 active;
    u16 flags;
    u16 unknown_04;
    u16 first;
    u16 last;
    u16 unknown_0A;
    Rotation rotation;
} PaletteEffect;

extern u16 data_03003860[];

void func_08146BB0(PaletteEffect *effect)
{
    Rotation *rotation = &effect->rotation;
    const u8 *colors = rotation->colors;
    u16 color = *(const u16 *)(colors + rotation->color_offset);

    if (--rotation->timer == 0) {
        u16 index;
        u16 insertion;

        if (effect->flags & 2) {
            /* BUG: with first 0 this never ends: index is unsigned, so it is
             * always >= 0.  No effect in the ROM rotates a range that starts
             * at 0; see docs/bugs/08146864. */
#ifdef BUGFIX
            for (index = effect->last; index > effect->first; index--)
#else
            for (index = effect->last; index >= effect->first; index--)
#endif
                data_03003860[index] = data_03003860[index - 1];
            insertion = effect->first;
        } else {
            for (index = effect->first; index <= effect->last; index++)
                data_03003860[index] = data_03003860[index + 1];
            insertion = effect->last;
        }
        data_03003860[insertion] = color;
        rotation->color_offset += 2;

        if (rotation->fixed_interval == 0) {
            rotation->interval_index++;
            if (rotation->interval_index >= rotation->interval_count)
                rotation->interval_index = 0;
            rotation->timer = rotation->intervals[rotation->interval_index];
        } else {
            rotation->timer = rotation->fixed_interval;
        }
        rotation->remaining--;
    }

    if (rotation->remaining == 0) {
        u16 repeat = effect->flags & 4;

        if (repeat) {
            rotation->remaining = rotation->length;
            rotation->color_offset = 0;
        } else {
            effect->active = 0;
        }
    }
}
