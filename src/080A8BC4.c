#include "ffta.h"

typedef struct TransferRecord {
    u8 status;
    u8 kind;
    u8 unknown_02[2];
    const void *source;
    void *destination;
    u32 control;
    u8 unknown_10[8];
    struct TransferRecord *next;
} TransferRecord;

/* The graphics an effect kind loads: its animations and sprites, the first
 * tile of its tiles in the unpacked sheet and their size in bytes. */
typedef struct {
    const u8 *animations;
    const u8 *sprites;
    u16 tile;
    u16 size;
} EffectGraphic;

/* One of the two tile banks: the kind loaded in it, 0 while it is empty, and
 * how many effects started since it was last used. */
typedef struct {
    u16 kind;
    u16 age;
} EffectBank;

typedef struct {
    const u8 *sprites;
    const u8 *animations;
    s16 number;
    u8 digits[4];
    s16 index;
    s16 remaining;
    u8 unknown_12[2];
    const u8 *current;
    const u8 *script;
    u8 palette;
    u8 active;
    u8 kind;
    u8 unknown_1F;
    s16 x;
    s16 height;
    s16 z;
    s16 screen_x;
    s16 screen_y;
    s16 depth;
} EffectSlot;

typedef struct {
    u8 unknown_00[0x10];
    TransferRecord transfers[2];
    u8 transfer;
    u8 unknown_49;
    u16 tile;
    u8 *graphics;
} EffectManager;

extern const u8 data_0841BE70[];
extern const u8 data_0841D050[];
extern const EffectGraphic data_083943FC[];
extern u8 data_06010000[];
extern void func_0801C918(s16 x, s16 height, s16 z, s16 *screen_x,
                          s16 *screen_y, s16 *depth);
extern void func_08000ADC(TransferRecord *entry, const void *source,
                          void *destination, u16 words);

/* 0x080A8BC4..0x080A8DB8: 500 bytes, including the literal pools.
 * Starts an effect in a free slot.  Kinds 0 and 1 show a number: its decimal
 * digits, without leading zeros and ended by 0xFF.  Any other kind needs its
 * graphics in one of two tile banks: a bank that holds the kind is reused,
 * otherwise an empty bank or the one unused for longest is loaded.
 * F0 B5 57 46 4E 46 45 46 E0 B4 85 B0 0D 1C 0D 98 0E 99 0F 9C A0 46 10 9F
 * BA 46 11 9F 01 26 6E 77 00 24 2B 84 68 84 A9 84 12 04 12 14 10 1C 00 2A
 * 00 DA 50 42 28 81 40 46 A8 77 2C 77 41 46 01 29 44 DC 00 29 42 DB 00 2A
 * 00 DB 2E 77 1B 48 68 60 1B 48 28 60 00 22 91 46 08 23 EF 5E 64 26 2C 1C
 * 26 34 02 94 28 1C 28 30 03 90 29 1C 2A 31 04 91 02 22 90 46 1C 3C 38 1C
 * 31 1C 99 F0 3B FD 01 1C 08 1C 70 43 3F 1A 00 29 02 D1 4B 46 00 2B 05 D0
 * 21 70 01 34 01 20 81 44 FF 20 20 70 01 21 49 42 88 44 30 1C 0A 21 99 F0
 * 25 FD 06 1C 42 46 00 2A E1 DA 68 68 01 68 40 18 A8 61 78 E0 70 BE 41 08
 * 50 D0 41 08 00 20 48 80 2A 81 70 E0 0D 4B 40 46 44 00 20 18 80 00 C1 18
 * 0A 68 6A 60 19 1D 40 18 00 68 28 60 10 68 12 18 AA 61 00 22 A4 46 29 1C
 * 26 31 02 91 2B 1C 28 33 03 93 2C 1C 2A 34 04 94 09 E0 00 00 FC 43 39 08
 * 90 00 53 46 C1 18 08 88 40 45 D7 D0 01 32 01 2A F6 DD 00 24 00 23 00 22
 * 51 46 08 88 3E 1C 48 36 4A 21 C9 19 89 46 00 28 0D D0 51 46 48 88 A0 42
 * 01 DD 13 1C 04 1C 04 31 01 32 01 2A 03 DC 08 88 00 28 F3 D1 13 1C 98 00
 * 50 44 00 22 92 46 00 21 44 46 04 80 41 80 2B 81 63 46 43 44 9B 00 21 48
 * 1B 18 1C 89 64 01 08 21 68 5E C2 00 12 18 31 78 C8 00 40 1A 80 00 10 30
 * 38 18 F9 6C 09 19 0A 32 4C 46 24 88 12 19 52 01 17 4F D2 19 5B 89 9B 08
 * 57 F7 BE FE 30 78 01 30 30 70 00 06 00 0E 01 28 01 D9 50 46 30 70 00 20
 * 28 82 E8 81 20 21 68 5E 22 22 A9 5E 24 23 EA 5E 03 9C 00 94 04 9F 01 97
 * 02 9B 73 F7 C3 FD 69 8C 28 8C 09 18 A8 8C 40 18 68 85 05 B0 38 BC 98 46
 * A1 46 AA 46 F0 BC 01 BC 00 47 00 00 FC 43 39 08 00 00 01 06
 */
void func_080A8BC4(void *list, EffectSlot *slot, s16 value, s16 x, s16 height,
                   s16 z, s32 kind, EffectBank *banks, EffectManager *manager)
{
    s32 i;

    slot->active = 1;
    slot->x = x;
    slot->height = height;
    slot->z = z;
    slot->number = value < 0 ? -value : value;
    slot->kind = kind;
    slot->palette = 0;
    switch (kind) {
    case 0:
    case 1: {
        s32 count;
        s32 rest;
        s32 divisor;
        s32 place;

        /* The byte is already 0 for a negative number, so the ROM stores only
         * the 1 (0x080A8C0E). */
        if (value < 0)
            slot->palette = 0;
        else
            slot->palette = 1;
        slot->animations = data_0841BE70;
        slot->sprites = data_0841D050;
        count = 0;
        rest = slot->number;
        for (place = 0, divisor = 100; place < 3; place++, divisor /= 10) {
            s32 digit = rest / divisor;

            rest -= digit * divisor;
            if (digit != 0 || count != 0) {
                slot->digits[count++] = digit;
                slot->digits[count] = 0xFF;
            }
        }
        slot->script = slot->animations + *(const u32 *)slot->animations;
        break;
    }
    default:
        slot->animations = data_083943FC[kind].animations;
        slot->sprites = data_083943FC[kind].sprites;
        slot->script = slot->animations + *(const u32 *)slot->animations;
        for (i = 0; ; i++) {
            /* The kind is in neither bank.  The ROM enters the loop at this
             * test (0x080A8CC4 to 0x080A8CDA) and has the comparison of the
             * kinds, 0x080A8CCC-0x080A8CD6, in front of it. */
            if (i >= 2) {
                s32 offset;
                s32 tile;
                s32 oldest = 0;
                s32 bank = 0;
                s32 j;

                for (j = 0; j < 2; j++) {
                    if (banks[j].kind == 0) {
                        bank = j;
                        break;
                    }
                    if (banks[j].age > oldest) {
                        bank = j;
                        oldest = banks[j].age;
                    }
                }
                banks[bank].kind = kind;
                banks[bank].age = 0;
                slot->number = bank;
                /* The ROM computes both, all but the + 10, before the record's
                 * address (0x080A8D2E-0x080A8D38). */
                offset = data_083943FC[kind].tile * 32;
                tile = slot->number * 9 + 10;
                func_08000ADC(&manager->transfers[manager->transfer],
                              manager->graphics + offset,
                              data_06010000 + (tile + manager->tile) * 32,
                              data_083943FC[kind].size / 4);
                if (++manager->transfer > 1)
                    manager->transfer = 0;
                break;
            }
            if (banks[i].kind == kind) {
                banks[i].age = 0;
                slot->number = i;
                break;
            }
        }
        break;
    }
    slot->remaining = 0;
    slot->index = 0;
    func_0801C918(slot->x, slot->height, slot->z, &slot->screen_x,
                  &slot->screen_y, &slot->depth);
    slot->depth = slot->x + slot->height + slot->z;
}
