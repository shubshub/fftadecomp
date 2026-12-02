#include "ffta.h"

/* Complete target: [0x080C2940, 0x080C32BE), 2430 bytes, 1085 instructions,
   including the jump tables at 0x080C29FC and 0x080C2AC4 (8 entries each)
   and the literal pools.
   Builds the ordered target list of one of the two result groups of the
   object func_080C47A8 (src/080C47A8.c) allocates: every entry with results
   is keyed by one unit statistic (or a derived score) chosen by MODE and
   inserted into a func_080C799C tree, each entry's results are reordered,
   and the entries are copied into OUT in the order func_080C7B9C (bit 0x80
   of MODE set) or func_080C7BC8 walks the tree.  Mode 8 first draws the mode
   from the object's choice list.  Its only caller is func_080C045C (bl at 0x080C077C and 0x080C078A:
   modes 8 and 0x87). */

typedef struct {
    void *actor;
} Unit080C2940;

/* The 0x14-byte result that func_080C2618 (src/080C2618.c) fills.  The
   halfwords at +4 are read as a list whose length is the halfword at +0xA
   (the loops at 0x080C2D78, 0x080C2DD2 and 0x080C2EC8). */
typedef struct {
    u16 action;
    u16 parameter;
    u16 effects[3];
    u16 effect_count;
    s16 value0C;
    s16 value0E;
    s8 value10;
    u8 flags;
    u8 unknown_12[2];
} Result080C2940;

/* As src/080C26EC.c lays out its group: 13 entries of 0x328 bytes, the
   count at +0x2908, 0x290C bytes in all (the size cleared at 0x080C2964). */
typedef struct {
    Unit080C2940 *owner;
    Result080C2940 results[40];
    u16 result_count;
} Entry080C2940;

typedef struct {
    Entry080C2940 entries[13];
    u16 count;
} Group080C2940;

/* The 0x5684-byte object of src/080C47A8.c: the two groups at +0x5C and
   +0x2968 (src/080C486C.c and src/080C4830.c count them at +0x2964 and
   +0x5270), then the choice list func_080C1C38 fills at +0x5276 and its
   length at +0x527E. */
typedef struct {
    u32 unknown_00;
    Unit080C2940 *unit;
    u8 unknown_08[0x54];
    Group080C2940 groups[2];
    u8 unknown_5274[2];
    u8 choices[8];
    u8 choice_count;
} Context080C2940;

typedef struct {
    u8 unknown_00[0x19];
    u8 category;
    u8 unknown_1A[2];
} Ability080C2940;

typedef void (*BufferInitializer080C2940)(void *destination, u32 size);
typedef void (*BufferCopier080C2940)(void *destination, const void *source,
                                     u32 size);

extern BufferInitializer080C2940 g_callbacks_0836D4B8[];
extern BufferCopier080C2940 data_0836D4BC[];
extern const Ability080C2940 data_0855187C[];

/* The ability record, as the siblings take it (`&data_0855187C[id]`,
   src/0813413C.c): the index is scaled before the table address is loaded
   (0x080C2F2E-0x080C2F36). */
#define ABILITY(id) (&data_0855187C[id])

extern void *func_08022840(u32 size);
extern void func_08022854(void *allocation);
extern void *func_08022868(void);
extern u32 func_08002804(void);
extern void *func_080C799C(void *owner);
extern void *func_080C7AB4(void *tree, void *value, s32 key);
extern s32 func_080C7B9C(void *tree, void **nodes);
extern s32 func_080C7BC8(void *tree, void **nodes);
extern void func_080C7B78(const void *node, Entry080C2940 **value, s32 *key);
extern void *func_080C7908(void *tree);
extern u32 func_080C7EA4(const void *object, u32 selector);
extern u8 func_080CD8FC(const void *actor);
extern u8 func_080CD9BC(const void *actor);
extern u8 func_080CD9D4(const void *actor);
extern u8 func_080CD9EC(const void *actor);
extern u8 func_080CDA04(const void *actor);
extern u8 func_080CDBCC(const void *actor);
extern u8 func_080CDAAC(const void *actor);
extern u8 func_080CDA4C(const void *actor);
extern u8 func_080CDCA4(const void *actor);
extern u8 func_08133970(u8 kind);
extern u16 func_080C13C8(const void *actor);

/* Whether RESULT lists EFFECT.  Inlined at 0x080C2D66 and 0x080C2D98 (the
   0/1 result is still tested at 0x080C2D88 and 0x080C2DB4). */
static inline u8 has_effect(const Result080C2940 *result, u16 effect)
{
    s32 n;

    for (n = 0; n < result->effect_count; n++)
        if (result->effects[n] == effect)
            return 1;
    return 0;
}

/* Whether RESULT heals HP: it lists an effect of mode 1 (func_08133970, the
   HP mode) and its total is negative, the game's sign for healing (as in
   docs/bugs/080C2314).  Inlined four times: 0x080C2DC4, 0x080C2DFC, 0x080C2E60
   and 0x080C2EE8. */
static inline u8 heals_hp(const Result080C2940 *result)
{
    s32 n;

    for (n = 0; n < result->effect_count; n++)
        if (func_08133970(result->effects[n]) == 1 && result->value0C < 0)
            return 1;
    return 0;
}

/* Whether RESULT heals with effect 0x27 or 0x44 (both mode 1, sign -1 in
   data_083A87B0): it lists one and its total is negative (0x080C2EB6). */
static inline u8 heals_with_27_44(const Result080C2940 *result)
{
    s32 n;

    for (n = 0; n < result->effect_count; n++)
        if ((result->effects[n] == 0x27 || result->effects[n] == 0x44) &&
            result->value0C < 0)
            return 1;
    return 0;
}

/* The first result with no action, or -1 (0x080C3004; the found block was
   moved out of the loop to 0x080C2C94). */
static inline s32 find_unused_result(const Entry080C2940 *entry)
{
    s32 n;

    for (n = 0; n < entry->result_count; n++)
        if (entry->results[n].action == 0)
            return n;
    return -1;
}

/* func_080C13C8's answer as 0 or 1, tested again at 0x080C3146: the same body
   as chooses_action in src/080C32C0.c. */
static inline u8 is_flagged(const void *actor)
{
    if (!func_080C13C8(actor))
        return 0;
    return 1;
}

/* OBJECT is the opaque object pointer the module passes around, as in
   src/080C486C.c and src/080C4830.c; its copy is stored after the other
   parameters (0x080C295A) and spilled after them (+0x28). */
void func_080C2940(void *object, u8 mode, u8 side, Group080C2940 *out)
{
    Context080C2940 *context = object;
    void **nodes;
    Group080C2940 *group;
    void *tree;
    s32 j;
    s32 k;
    s32 i;
    s32 count;
    s32 last;
    Result080C2940 swap;
    Entry080C2940 *entry;
    s32 key;

    g_callbacks_0836D4B8[0](out, sizeof(*out));
    nodes = func_08022840(13 * sizeof(*nodes));
    if (side)
        group = &context->groups[1];
    else
        group = &context->groups[0];
    tree = func_080C799C(func_08022868());

    if (mode == 8) {
        u8 n;

        side = 0x80;
        for (n = 0; n < context->choice_count; n++) {
            if (n >= context->choice_count - 1 ||
                (s16)((s16)func_08002804() % 101) > 50) {
                switch (context->choices[n]) {
                case 0:
                    mode = 0x80;
                    break;
                case 1:
                    if ((s16)((s16)func_08002804() % 101) <= 50)
                        mode = 0x80;
                    else
                        mode = 0x81;
                    break;
                case 2:
                    if ((s16)((s16)func_08002804() % 101) <= 50)
                        mode = 0x80;
                    else
                        mode = 0x82;
                    break;
                case 3:
                    mode = 3;
                    break;
                case 4:
                    mode = 0x83;
                    break;
                case 5:
                    mode = 4;
                    break;
                case 6:
                    mode = 5;
                    break;
                case 7:
                    mode = 0;
                    break;
                }
                break;
            }
        }
    }

    for (i = 0; i < group->count; i++) {
        if (group->entries[i].result_count == 0)
            continue;

        switch (mode & 0x7F) {
        case 0:
            func_080C7AB4(tree, &group->entries[i],
                          func_080C7EA4(group->entries[i].owner->actor, 0x13));
            break;
        case 3:
            func_080C7AB4(tree, &group->entries[i],
                          func_080C7EA4(group->entries[i].owner->actor, 0x15));
            /* BUG: no break: case 3 runs on into case 1 (0x080C2B1A falls
             * into 0x080C2B1E), so every entry is inserted twice.  With more
             * than six entries the tree then holds more nodes than the
             * 13-slot NODES buffer and OUT have room for. */
#ifdef BUGFIX
            break;
#endif
        case 1:
            func_080C7AB4(tree, &group->entries[i],
                          func_080C7EA4(group->entries[i].owner->actor, 0x18));
            break;
        case 2:
            func_080C7AB4(tree, &group->entries[i],
                          func_080C7EA4(group->entries[i].owner->actor, 0x1A));
            break;
        case 5:
            func_080C7AB4(tree, &group->entries[i],
                          func_080C7EA4(group->entries[i].owner->actor, 0x23));
            break;
        case 4: {
            s32 statuses = 0;

            if (func_080CD8FC(group->entries[i].owner->actor))
                statuses++;
            if (func_080CD9BC(group->entries[i].owner->actor))
                statuses++;
            if (func_080CD9D4(group->entries[i].owner->actor))
                statuses++;
            if (func_080CD9EC(group->entries[i].owner->actor))
                statuses++;
            if (func_080CDA04(group->entries[i].owner->actor))
                statuses++;
            if (func_080CDBCC(group->entries[i].owner->actor))
                statuses++;
            if (func_080CDAAC(group->entries[i].owner->actor))
                statuses++;
            if (func_080CDA4C(group->entries[i].owner->actor))
                statuses++;
            if (func_080CDCA4(group->entries[i].owner->actor))
                statuses++;
            func_080C7AB4(tree, &group->entries[i], statuses);
            break;
        }
        case 7: {
            s32 third = func_080C7EA4(group->entries[i].owner->actor, 0x14) / 3;
            s32 hp = func_080C7EA4(group->entries[i].owner->actor, 0x13);

            if (hp <= third)
                func_080C7AB4(tree, &group->entries[i], hp);
            else
                func_080C7AB4(tree, &group->entries[i],
                              (s16)((s16)func_08002804() % 0x201) + 0x10000);
            break;
        }
        case 6: {
            s32 best = -0x10000;
            s32 n;

            for (n = 0; n < group->entries[i].result_count; n++)
                if (best <= group->entries[i].results[n].value0E)
                    best = group->entries[i].results[n].value0E;
            func_080C7AB4(tree, &group->entries[i], best);
            break;
        }
        }

        /* The ROM keeps result_count - 1 in its own frame word, sp+0x34: stored
           at 0x080C2CEC and reloaded for the outer bottom test at 0x080C2FE0. */
        last = group->entries[i].result_count - 1;
        for (j = 0; j < last; j++) {
            for (k = j + 1; k < group->entries[i].result_count; k++) {
                s32 first = group->entries[i].results[j].value0C;
                s32 second = group->entries[i].results[k].value0C;

                if (side == 0) {
                    /* BUG: tests result I of the entry (I * 0x33C at
                     * 0x080C2D5C) where the other tests read result J. */
#ifdef BUGFIX
                    if (has_effect(&group->entries[i].results[j], 0x10))
                        continue;
#else
                    if (has_effect(&group->entries[i].results[i], 0x10))
                        continue;
#endif
                    if (!has_effect(&group->entries[i].results[k], 0x10)) {
                        if (second > 0)
                            continue;
                        if (first < 0) {
                            if (heals_hp(&group->entries[i].results[j])) {
                                if (!heals_hp(&group->entries[i].results[k]))
                                    continue;
                            } else {
                                if (!heals_hp(&group->entries[i].results[k]) &&
                                    (s16)((s16)func_08002804() % 101) > 49)
                                    continue;
                            }
                        }
                        if (!heals_with_27_44(&group->entries[i].results[j]) &&
                            !heals_hp(&group->entries[i].results[k]))
                            continue;
                    }
                } else {
                    if (group->entries[i].results[j].action != 0 &&
                        ABILITY(group->entries[i].results[j].action)->category == 3 &&
                        group->entries[i].results[k].action != 0 &&
                        ABILITY(group->entries[i].results[k].action)->category != 3)
                        break;
                    if (second < 0)
                        continue;
                    if (first > 0) {
                        if (group->entries[i].results[j].value10 <
                            group->entries[i].results[k].value10)
                            continue;
                        if (group->entries[i].results[j].value10 ==
                                group->entries[i].results[k].value10 &&
                            (s16)((s16)func_08002804() % 101) > 49)
                            continue;
                    }
                }
                data_0836D4BC[0](&swap, &group->entries[i].results[j], sizeof(swap));
                data_0836D4BC[0](&group->entries[i].results[j],
                                 &group->entries[i].results[k], sizeof(swap));
                data_0836D4BC[0](&group->entries[i].results[k], &swap, sizeof(swap));
            }
        }

        if (side && group->entries[i].result_count > 10) {
            s32 unused = find_unused_result(&group->entries[i]);

            group->entries[i].result_count = 10;
            if (unused >= 10) {
                if (unused > 10)
                    data_0836D4BC[0](&group->entries[i].results[10],
                                     &group->entries[i].results[unused],
                                     sizeof(Result080C2940));
                group->entries[i].result_count++;
            }
        }
    }

    if (mode & 0x80)
        count = func_080C7B9C(tree, nodes);
    else
        count = func_080C7BC8(tree, nodes);

    for (i = 0; i < count; i++) {
        func_080C7B78(nodes[i], &entry, &key);
        out->entries[out->count].owner = entry->owner;
        out->entries[out->count].result_count = entry->result_count;
        data_0836D4BC[0](out->entries[out->count].results, entry->results,
                         entry->result_count * sizeof(Result080C2940));
        out->count++;
    }

    if (side == 0) {
        s16 third = func_080C7EA4(context->unit->actor, 0x14) / 3;

        if (is_flagged(context->unit->actor) ||
            third >= (s16)func_080C7EA4(context->unit->actor, 0x13)) {
            s32 pos = -1;

            for (i = 0; i < out->count; i++) {
                if (out->entries[i].owner == context->unit) {
                    pos = i;
                    break;
                }
            }
            if (pos > 0) {
                Entry080C2940 *saved = func_08022840(sizeof(Entry080C2940));

                data_0836D4BC[0](saved, &out->entries[0], sizeof(Entry080C2940));
                data_0836D4BC[0](&out->entries[0], &out->entries[pos],
                                 sizeof(Entry080C2940));
                data_0836D4BC[0](&out->entries[pos], saved,
                                 sizeof(Entry080C2940));
                func_08022854(saved);
            }
        }
    }

    for (i = 0; i < out->count; i++) {
        if (out->entries[i].result_count != 0) {
            s32 end = 0;
            s32 sign = out->entries[i].results[0].value0C;

            /* Only a positive first result reaches the loop, so its
             * `sign == 0` and `sign < 0` tests (0x080C3236, 0x080C3250)
             * never pass; the ROM keeps both. */
            if (sign > 0) {
                for (j = 1; j < out->entries[i].result_count; j++) {
                    s32 value = out->entries[i].results[j].value0C;

                    if (sign == 0) {
                        sign = value;
                        end = j;
                    } else if (value != 0) {
                        if ((value < 0 && sign < 0) || (value > 0 && sign > 0)) {
                            end = j;
                        } else {
                            out->entries[i].results[end].value10 = 100;
                            break;
                        }
                    }
                }
            }
            out->entries[i].results[out->entries[i].result_count - 1].value10 = 100;
        }
    }

    func_080C7908(tree);
    func_08022854(nodes);
}
