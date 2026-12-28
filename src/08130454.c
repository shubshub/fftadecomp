#include "ffta.h"

extern s32 func_080C7EA4(const void *unit, u32 selector);
extern s32 func_0812F0D8(const void *unit, u16 *entries);
extern s32 func_0812FE38(const void *source, const void *target, u16 entry,
                         u16 first, u16 second, u8 mode, u8 kind);
extern u8 func_08130868(void *source, void *target);

/* An inlined copy of func_0813079C (src/0813079C.c). */
static inline int inlined_0813079C(void *source, void *target, u16 entry,
                                   u16 first, u16 second, u8 mode)
{
    return func_0812FE38(source, target, entry, first, second, mode, 0);
}

/* Complete [0x08130454, 0x081304E0): 140 bytes, 60 instructions.
 * The damage of the source's first equipped weapon, scaled by a selector of
 * the unit and by percent, and limited to three digits. */
s16 func_08130454(void *source, void *target, s32 percent)
{
    u16 entries[2];
    s32 value;
    s32 base;
    s32 scale;

    if (func_08130868(source, target))
        return 0;

    /* The sum starts at 0 after the early return and before the weapon list is
     * read, as in src/0812F5E0.c: r4 is set to 0 at 0x0813046C, ahead of the
     * call at 0x08130472, and holds the result from 0x0813048C on.
     * src/080BDECC.c sums the same damage for each weapon. */
    value = 0;
    func_0812F0D8(source, entries);
    value += inlined_0813079C(source, target, 0, entries[0], 0, 2);

    if (percent)
        base = func_080C7EA4(source, 0x26) * 4 + 10;
    else
        base = 10;
    /* Computed before the two multiplications (0x081304A4-0x081304A6). */
    scale = percent + 100;
    value = base * value * scale;
    value = value / 1000;
    if (value > 999)
        value = 999;
    if (value < -999)
        value = -999;
    return value;
}
