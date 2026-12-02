#include "ffta.h"

extern u8 func_08130868(void *source, void *target);
extern s32 func_0812F0D8(const void *object, u16 *entries);
extern s32 func_0812FE38(const void *, const void *, u16, u16, u16, u8, u8);
extern s32 func_080C7EA4(const void *, u32);

// Complete [0x08130454, 0x081304E0): 140 bytes.
s16 func_08130454(void *source, void *target, s32 percent)
{
    u16 entries[2];
    s32 value;
    u8 mode;
    u16 equip;
    s32 base;
    s32 scale;

    if (func_08130868(source, target))
        return 0;
    /* Inert: the call below replaces it, but its zero is in the ROM: set in
     * r4 at 0x0813046C before the call at 0x08130472, and stored as the
     * fifth and seventh arguments at 0x0813047C and 0x08130480. */
    value = 0;
    func_0812F0D8(source, entries);
    equip = entries[0];
    mode = 2;
    value = func_0812FE38(source, target, 0, equip, 0, mode, 0);
    if (percent)
        base = func_080C7EA4(source, 0x26) * 4 + 10;
    else
        base = 10;
    scale = percent + 100;
    value = base * value * scale;
    value = value / 1000;
    if (value > 999)
        value = 999;
    if (value < -999)
        value = -999;
    return value;
}
