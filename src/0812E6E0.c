#include "ffta.h"

/* Complete [0x0812E6E0, 0x0812EA42): 866 bytes, 362 reachable instructions.
 * Returns 1 when case `kind` holds for the two units and `action` (0: none),
 * else 0.  src/0812EA44.c passes func_0812E6A4(target) as `kind`. */
typedef struct {
    u8 unknown_00[0xF6];
    u8 x;
    u8 y;
} Unit;

extern s32 func_0812E55C(const Unit *unit, u16 *entries);
extern u32 func_080CCD50(u16 index, u8 selector);
extern u8 func_080CDAAC(const Unit *unit);
extern u8 func_080CD944(const Unit *unit);
extern u8 func_080CD8B4(const Unit *unit);
extern u8 func_080CD8CC(const Unit *unit);
extern u8 func_080CD8E4(const Unit *unit);
extern u8 func_080C8240(const Unit *unit);
extern s32 func_080C7EA4(const Unit *unit, u32 selector);
extern s32 func_080CA7A4(u16 entry, u8 selector);
extern u8 func_081306E0(const Unit *source, const Unit *target, u16 action);
extern s32 func_08130200(const Unit *source, const Unit *target, u16 action,
                         u16 equipment, u16 attribute, u16 mode);
extern s32 func_0812E1A8(const Unit *unit, u8 x, u8 y, u8 other_x, u8 other_y,
                         u16 entry, u8 flag);

/* An inlined copy of func_0812F0D8 (src/0812F0D8.c). */
static inline s32 get_entries(const Unit *unit, u16 *entries)
{
    return func_0812E55C(unit, entries);
}

u8 func_0812E6E0(const Unit *source, const Unit *target, u16 action, u16 kind)
{
    u16 source_entries[2];   /* func_0812E55C fills two */
    u16 target_entries[2];

    if (source == target)
        return 0;
    get_entries(source, source_entries);
    get_entries(target, target_entries);
    if (action == 0x109)
        return 0;

    switch (kind) {
    case 1:
    case 2:
    case 3:
        if (func_080CDAAC(target) && kind == 2)
            break;
        if (func_080CD944(target) && kind == 3)
            break;
        if (func_080CD8B4(target) && kind == 1)
            break;
        if (action && func_080CCD50(action, 0x11))
            break;
        if (func_081306E0(source, target, action)) {
            if (action == 0x120 ||
                func_08130200(source, target, action, source_entries[0], 0,
                              2) > 0)
                return 1;
        }
        break;
    case 4:
        if (action && func_080C8240(source) != func_080C8240(target) &&
            func_080CCD50(action, 0x1B))
            return 1;
        break;
    case 5:
        if (!action)
            return 1;
        break;
    case 6:
        if (source_entries[0]) {
            /* u8 here (lsls #24 at 0x0812E82A), the full word in case 9 (0x0812E8E8). */
            u8 attribute = func_080CA7A4(source_entries[0], 3);

            if (attribute == 13 || attribute == 14) {
                if (!action ||
                    (func_080CCD50(action, 3) && !func_080CCD50(action, 0x11)))
                    return 1;
            }
        }
        break;
    case 7:
        if (!action &&
            func_0812E1A8(target, target->x, target->y, source->x, source->y,
                          target_entries[0], 1))
            return 1;
        break;
    case 8:
    case 10:
        if (!action ||
            (func_080CCD50(action, 0x1D) && !func_080CCD50(action, 0x11))) {
            /* Always true here: 0x0812E6F0 returned 0 for equal units.  The ROM
             * makes the test again at 0x0812E8AA. */
            if (source != target &&
                func_0812E1A8(target, target->x, target->y, source->x,
                              source->y, target_entries[0], 1))
                return 1;
        }
        break;
    case 9:
        if (!action) {
            s32 attribute = func_080CA7A4(source_entries[0], 3);

            if ((attribute == 13 || attribute == 14) &&
                func_0812E1A8(target, target->x, target->y, source->x,
                              source->y, source_entries[0], 1))
                return 1;
        }
        break;
    case 11:
        if (action && !func_080CCD50(action, 0x11) &&
            func_080CCD50(action, 0x1A))
            return 1;
        break;
    case 12:
        if (!action ||
            (func_080CCD50(action, 0x1D) && !func_080CCD50(action, 0x11))) {
            if (func_081306E0(source, target, action) &&
                func_08130200(source, target, action, source_entries[0], 0,
                              2) > 0 &&
                !func_080CD8CC(target))
                return 1;
        }
        break;
    case 13:
        if (func_080C7EA4(target, 0x15) &&
            func_08130200(source, target, action, source_entries[0], 0,
                          2) > 0) {
            if (!action ||
                (!func_080CCD50(action, 0x11) &&
                 func_081306E0(source, target, action)))
                return 1;
        }
        break;
    case 14:
        if (!func_080CD8E4(target) && func_081306E0(source, target, action) &&
            func_08130200(source, target, action, source_entries[0], 0,
                          2) > 0) {
            if (!action || !func_080CCD50(action, 0x11))
                return 1;
        }
        break;
    case 15:
        if (action && func_080CCD50(action, 0x1C) &&
            !func_080CCD50(action, 0x11))
            return 1;
        break;
    }
    return 0;
}
