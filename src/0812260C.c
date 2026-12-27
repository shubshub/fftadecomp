#include "ffta.h"

typedef struct {
    u8 unknown_00[0x28];
    u16 flags;
    u8 unknown_2A[0xDE];
} SceneRecord;

typedef struct {
    SceneRecord *record;
} Entry0812260C;

typedef struct {
    u8 unknown_0000[0x2178];
    u8 record_numbers[3];
    u8 unknown_217B[0xD41];
    SceneRecord records[13];
    u8 unknown_3C24[0x82];
    u16 current_record;
} SceneState0812260C;

extern SceneRecord g_state_02000080[];
extern SceneState0812260C g_state_02000000;

void *func_08096D7C(void);
void *func_08125578(u8 selector);
void *func_08099560(void *party, void *object);
u32 func_08099CDC(void *party, Entry0812260C **out);
u8 func_080C8240(SceneRecord *record);
u8 func_080C8260(SceneRecord *record);
u8 func_080C8298(SceneRecord *record);
s32 func_080C7EA4(const void *object, u32 selector);
SceneRecord *func_08121CB4(u8 selector);

/* Puts a record's 1-based number into one of the three slots.  src/08123234.c
 * reads them back with the same switch. */
static inline void store_record_number(SceneState0812260C *state, u8 slot, s32 index)
{
    switch (slot) {
    case 0:
        state->record_numbers[0] = index + 1;
        break;
    case 1:
        state->record_numbers[1] = index + 1;
        break;
    case 2:
        state->record_numbers[2] = index + 1;
        break;
    }
}

/* Complete [0x0812260C, 0x0812276E): 354 bytes, including literal pools.
 *
 * Script command.  For selectors 0xFE and 0xFF it marks a unit with flag 0x400:
 * the first record if the unit func_08125578(2) finds has an object, or else
 * the first unit in the scene that passes the tests.  Any other selector names
 * one of the twelve records at 0x02002FC4, whose 1-based number goes to slot
 * script[2]; slot 0 also becomes the current record. */
u32 func_0812260C(void *context, const u8 *script)
{
    s32 i = 0;
    SceneRecord *target;
    SceneRecord *record;

    if (script[1] > 0xFD) {
        void *party = func_08096D7C();

        if (func_08099560(party, func_08125578(2))) {
            /* The ROM keeps one copy of this and of the store below (0x081226CC). */
            g_state_02000080[0].flags |= 0x400;
        } else {
            Entry0812260C *entries[13];
            s32 count = func_08099CDC(func_08096D7C(), entries);

            target = 0;
            for (; i < count; i++) {
                Entry0812260C *entry = entries[i];

                if (func_080C8240(entry->record) || func_080C8260(entry->record) ||
                    func_080C8298(entry->record))
                    continue;
                if (script[1] == 0xFE) {
                    u8 kind = func_080C7EA4(entry->record, 1);

                    if (kind == 0x5E || kind == 10 || kind == 9 || kind == 4 || kind == 12)
                        continue;
                }
                target = entry->record;
                break;
            }
            record = g_state_02000080;
            for (i = 0; i < 24; i++, record++) {
                if (record == target) {
                    record->flags |= 0x400;
                    break;
                }
            }
        }
    } else {
        target = func_08121CB4(script[1]);
        record = &g_state_02000000.records[1];

        for (; i < 12; i++, record++) {
            if (record == target) {
                u8 slot;

                store_record_number(&g_state_02000000, script[2], i);
                /* The ROM reads script[2] again (0x08122738).  slot is 0 in the
                 * branch, but the ROM still adds the array's offset 0x2178 to
                 * the state's address there (0x0812273E). */
                slot = script[2];
                if (slot == 0)
                    g_state_02000000.current_record = g_state_02000000.record_numbers[slot];
                break;
            }
        }
    }
    return 0x110;
}
