#include "ffta.h"

/* 0x080A92E4..0x080A93FC: 280 bytes, including literal pools.
 * F0 B5 57 46 4E 46 45 46 E0 B4 8A B0 00 04 00 0C
 * 06 90 12 04 17 0C 00 20 05 90 09 04 08 14 82 46
 * 1B 04 1A 14 91 46 18 4C A4 46 05 AD A8 46 07 91
 * 08 93 05 9A 1F 2A 1D DC 56 46 09 96 4D 46 2C 20
 * 11 1C 41 43 08 1C 74 30 64 46 03 19 03 38 04 19
 * 20 78 00 28 08 D0 00 26 98 5F 09 9E B0 42 03 D1
 * 04 26 98 5F A8 42 11 D0 2C 33 2C 34 2C 31 01 32
 * 1F 2A ED DD 00 26 00 2E 10 D0 38 04 80 21 09 03
 * 40 18 07 0C D5 E7 00 00 E8 F9 00 02 50 1C 42 46
 * 10 60 08 1C 54 30 64 46 26 18 EC E7 00 22 03 49
 * 54 31 48 7F 00 28 03 D1 0E 1C 06 E0 E8 F9 00 02
 * 2C 31 01 32 1F 2A F4 DD 00 26 00 2E 20 D0 14 4C
 * 20 6D 06 9D 2A 04 12 14 07 99 0B 14 39 04 09 14
 * 00 91 08 9D 29 14 01 91 12 99 02 91 0D 49 65 18
 * 03 95 04 94 31 1C FF F7 FB FB 01 21 28 88 00 28
 * 02 D0 68 88 01 30 68 80 04 35 01 39 00 29 F5 DA
 * 0A B0 38 BC 98 46 A1 46 AA 46 F0 BC 01 BC 00 47
 * E8 F9 00 02 D4 05 00 00
 */
typedef struct {
    u8 unknown_00[0x1D];
    u8 active;
    u8 unknown_1E[2];
    s16 x, height, z;
    u8 unknown_26[6];
} Effect;

typedef struct {
    u16 active;
    u16 count;
} Counter;

typedef struct {
    u8 unknown_00[0x50];
    void *list;
    Effect effects[32];
    Counter counters[2];
} EffectManager;

extern EffectManager data_0200F9E8;
extern void func_080A8BC4(void *list, Effect *slot, s16 mode, s16 x, s16 height,
                          s16 z, s32 effect, Counter *counters, EffectManager *manager);

/* The next active effect at (x, z), from *cursor on.  The caller's cursor
 * stays in its stack frame (sp + 0x14, address kept in r8) because its
 * address is passed here. */
static inline Effect *next_at(EffectManager *manager, s16 x, s16 z, int *cursor)
{
    int i;

    for (i = *cursor; i < 32; i++) {
        if (manager->effects[i].active && manager->effects[i].x == x &&
            manager->effects[i].z == z) {
            *cursor = i + 1;
            return &manager->effects[i];
        }
    }
    return 0;
}

static inline Effect *first_free(EffectManager *manager)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (!manager->effects[i].active)
            return &manager->effects[i];
    }
    return 0;
}

void func_080A92E4(s16 mode, s16 x, s16 height, s16 z, s32 effect)
{
    Effect *slot;
    int cursor = 0;
    int i;

    do {
        slot = next_at(&data_0200F9E8, x, z, &cursor);
        if (slot)
            height += 8;
    } while (slot);
    slot = first_free(&data_0200F9E8);
    if (slot) {
        func_080A8BC4(data_0200F9E8.list, slot, mode, x, height, z, effect,
                      data_0200F9E8.counters, &data_0200F9E8);
        for (i = 0; i < 2; i++) {
            if (data_0200F9E8.counters[i].active)
                data_0200F9E8.counters[i].count++;
        }
    }
}
