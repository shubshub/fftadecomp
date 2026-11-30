#include "ffta.h"

/* Complete [0x080A433C, 0x080A52D2): 3990 bytes, including the literal
 * pools and the jump tables at 0x080A4B0C, 0x080A4CAC and 0x080A505C.
 *
 * Builds the effect sequences of one action into the state that
 * func_080A8194 allocated: one sequence per target in data_0200F888, then
 * the follow-up commands (counters, reactions, status effects) that the
 * targets' entries queue, until no command is left.
 *
 * Read off the ROM rather than chosen:
 *  - build is assigned once and never cleared, yet every pass still tests
 *    it (0x080A44EA: cmp r2, #0 on the 1 just stored for more).  Only a
 *    variable set once to a constant leaves that test: CSE cannot see the
 *    value across the loop head, and reload substitutes the constant.
 *  - pending is a per-pass local copied from first_pass before the empty-
 *    sequence test (0x080A4708, held in r3 across it) and set to 1 for the
 *    moved-entries call, which passes it too.
 *  - The linked-entry search in status 15 reads the object through the
 *    entries base (0x080A4D6A: sb + index * 0x2C), not through the folded
 *    saved + index * 0x2C + 0x20 that saved->entries[index] gives.
 *
 * The block-11 find_entry result is written without a check.  It looks up
 * entries[0]'s own object, so it is 0 only if the new sequence is empty
 * (movs r5, #0 at 0x080A47F0); the strh at 0x080A47FE then targets
 * 0x0000001E, in the BIOS ROM, which ignores writes.  The same block reads
 * entries[0].object unchecked before it, so the developer took the flag
 * build as never empty: its last pass runs in mode 2, where
 * func_080A39F8 takes the unit on the chosen tile.  The status-15
 * expansion, whose search can fail, does test its result. */

typedef struct {
    u8 unknown_00[0x1C];
    u16 unknown_1c;
    u8 unknown_1e[0xF6 - 0x1E];
    u8 x;
    u8 y;
} Unit080A433C;

typedef struct {
    Unit080A433C *unit;
    u8 unknown_04[4];
    u16 x;
    u8 unknown_0a[2];
    u16 y;
    u8 unknown_0e[0x80 - 0x0E];
    void *unknown_80;
} Actor080A433C;

typedef struct {
    Actor080A433C *object;
    u8 unknown_04[8];
    u16 flags;
    u16 kind;
    u32 conditions;
    u8 unknown_14[0x0A];
    s16 unknown_1e;
    u8 unknown_20[0x0C];
} Entry080A433C;

typedef struct {
    Actor080A433C *actor;
    u16 flags;
    u8 unknown_06[3];
    u8 kind;
    u8 x;
    u8 y;
    u8 unknown_0c[4];
    u16 resource;
    u8 unknown_12[0x0A];
    u8 selection;
    u8 unknown_1d[3];
    Entry080A433C entries[14];
    void *tasks[14];
    u8 count;
    u8 unknown_2c1[3];
} Sequence080A433C;

typedef struct {
    Actor080A433C *first[6];
    Actor080A433C *second[6];
    u16 count;
} SelectionList080A433C;

typedef struct {
    Sequence080A433C sequences[14];
    void *unknown_26b8;
    u8 unknown_26bc;
    u8 count;
    u8 unknown_26be[0x33C4 - 0x26BE];
    SelectionList080A433C selection;
} State080A433C;

typedef struct {
    Actor080A433C *actor;
    Actor080A433C *source;
    u16 action;
    u8 x;
    u8 y;
    u16 mode;
    u8 type;
    u8 unknown_0f;
} Command080A433C;

typedef void (*BufferInitializer)(void *destination, u32 size);
typedef void (*BufferCopier)(void *destination, const void *source, u32 size);

extern BufferInitializer g_callbacks_0836D4B8[];
extern BufferCopier data_0836D4BC[];
extern u16 data_0200F888[];
extern u8 data_0200F890;

extern void func_0809AAC8(void *object);
extern u32 func_08002804(void);
extern void *func_08022840(u32 size);
extern void func_08022854(void *object);
extern s32 func_0812F0D8(const void *unit, u16 *entries);
extern u32 func_080CCD50(u16 index, u8 selector);
extern s16 func_0812ED98(const void *unit, u16 entry);
extern s32 func_080C7EA4(const void *unit, u32 selector);
extern s32 func_080A39F8(Sequence080A433C *sequence, Actor080A433C *actor,
                         void *context, Actor080A433C *source, s8 x, s8 y,
                         u16 action, u16 target, u8 mode,
                         Actor080A433C *previous, void *work, u8 coin);
extern u8 func_080A4274(Sequence080A433C *sequence,
                        SelectionList080A433C *selection, void *context);
extern Actor080A433C *func_08099494(void *owner, Actor080A433C *object);
extern void func_080A21B4(SelectionList080A433C *selection,
                          Actor080A433C *first, Actor080A433C *second);
extern void *func_080B3150(Actor080A433C *actor, s8 x, s8 y, u16 target);
extern s16 func_080B42D4(void *state);
extern void func_0809920C(Actor080A433C *actor, u8 selection);
extern void func_0809915C(Actor080A433C *actor, u8 selection);
extern u8 func_080A23B8(Sequence080A433C *sequence, Actor080A433C *actor,
                        void *context, u8 pending, u8 more, void *work,
                        u8 coin, u8 animate);
extern void func_080A22F0(Sequence080A433C *sequence);
extern u8 func_080C8280(const void *unit);
extern u8 func_080A8858(const void *entry, u8 selector);
extern void func_080CDEEC(void *unit, u8 enabled);
extern u8 func_080CD6A8(const void *unit);
extern void func_08133B84(void *unit, u32 record_index);
extern u8 func_080B4C90(void *source, void *target, u16 action, u16 value);
extern u16 func_0812EA44(const void *source, const void *target,
                         u16 identifier);
extern u8 func_080CD92C(const void *unit);
extern u8 func_080CDCBC(const void *unit);
extern u8 func_080CD8B4(const void *unit);
extern u8 func_080CDAAC(const void *unit);
extern u8 func_080CD944(const void *unit);
extern u8 func_080CD8CC(const void *unit);
extern u8 func_080CD8E4(const void *unit);

/* An inlined copy of func_080A4274's update_entry (src/080A4274.c); this
 * expansion is 0x080A4744..0x080A47A2, where the result is unused. */
static inline u8 update_entry(Entry080A433C *entry,
                              SelectionList080A433C *selection, void *context)
{
    Actor080A433C *replacement = func_08099494(context, entry->object);
    s32 i;

    if (replacement == 0 || (entry->flags & 0x40)) {
        return 0;
    }
    for (i = 0; i < selection->count; i++) {
        if (selection->first[i] == entry->object) {
            return 0;
        }
        if (selection->second[i] == entry->object) {
            return 0;
        }
    }
    func_080A21B4(selection, entry->object, replacement);
    entry->object = replacement;
    return 1;
}

/* The entry of a sequence that holds an object, or 0.  The ROM expands it
 * twice: 0x080A47CA..0x080A47F0 and 0x080A4DA6..0x080A4DD0. */
static inline Entry080A433C *find_entry(Sequence080A433C *sequence,
                                        Actor080A433C *object)
{
    s32 i;

    for (i = 0; i < sequence->count; i++) {
        if (sequence->entries[i].object == object)
            return &sequence->entries[i];
    }
    return 0;
}

/* Whether a unit is down (1), in critical condition (2) or neither (3);
 * the same test is written out twice in func_080A2210 (src/080A2210.c).
 * This expansion is 0x080A4F06..0x080A4F4C. */
static inline u32 unit_condition(const void *unit)
{
    u32 condition;

    if (func_080C8280(unit))
        condition = 1;
    else if (func_080CD92C(unit) ? func_080CDCBC(unit)
             : (u32)func_080C7EA4(unit, 0x13)
                   <= ((u32)func_080C7EA4(unit, 0x14) >> 2))
        condition = 2;
    else
        condition = 3;
    return condition;
}

void func_080A433C(State080A433C *state, Actor080A433C *actor, s8 x, s8 y,
                   u16 action, u16 target, u8 flag, u8 selection)
{
    s32 i;
    u8 count;
    s32 first_pass;
    u8 index;
    s8 cur_x;
    s8 cur_y;
    u16 cur_action;
    u8 mode;
    u8 more;
    u8 linked;
    u8 result;
    u8 flagged;
    u16 original;
    void *buffer;
    Command080A433C *commands;
    Command080A433C *out;
    Actor080A433C *cur_actor;
    Actor080A433C *previous;
    Sequence080A433C *saved;
    Sequence080A433C *copy;
    Sequence080A433C *source;
    void *work;
    u8 coin;
    u8 first;
    u8 marked;
    u8 animate;
    u8 moved;
    Sequence080A433C *seq;
    Sequence080A433C *next;
    s32 j;
    s32 remaining;
    Entry080A433C *entry;
    u16 status;
    u32 condition;
    u8 build = 1; /* never cleared; see the header */

    func_0809AAC8(actor->unknown_80);
    original = action;
    commands = 0;
    buffer = 0;
    out = 0;
    if (action == 0xE9)
        action = (s16)func_08002804() % 8 + 0x44;
    if (action == 0x149)
        action = (s16)func_08002804() % 5 + 0x138;
    if (flag == 0) {
        buffer = func_08022840(0x100);
        g_callbacks_0836D4B8[0](buffer, 0x100);
        commands = out = buffer;
    }
    coin = (s16)func_08002804() % 101 > 49;
    seq = 0;
    copy = func_08022840(sizeof(Sequence080A433C));
    work = func_08022840(0x1000);
    first_pass = flag ^ 1;
    saved = 0;
    actor->unit->x = actor->x >> 5;
    actor->unit->y = actor->y >> 5;
    cur_x = x;
    cur_y = y;
    cur_actor = actor;
    count = func_0812F0D8(actor->unit, data_0200F888);
    if (count == 0) {
        count = 1;
        data_0200F888[0] = 0;
    }
    if ((action != 0 && func_080CCD50(action, 0x1B)) || action == 0x109) {
        data_0200F888[0] = target;
        count = 1;
    }
    if (action == 0xDF) {
        data_0836D4BC[0](&data_0200F888[count], data_0200F888, count * 2);
        count *= 2;
    }
    cur_action = action;
    mode = 0;
    index = 0;
    data_0200F890 = 1;
    source = 0;
    result = 0;
    first = 1;
    animate = 1;
    marked = 0;
    for (;;) {
        s32 pending;

        previous = 0;
        linked = 0;
        more = 1;
        flagged = 0;
        if (build) {
            for (i = 0; i < count; i++) {
                seq = &state->sequences[state->count];
                if (i + 1 >= count && flag && state->unknown_26b8 == 0)
                    mode = 2;
                if (flag || ((cur_action == 0 || cur_action == 0xDF)
                             && i + 1 < count))
                    more = 0;
                if (cur_action != 0 && mode != 8 && mode != 9 && mode != 12
                    && mode != 11 && cur_actor != 0) {
                    if (original != action && action == cur_action)
                        remaining = func_0812ED98(cur_actor->unit, original);
                    else
                        remaining = func_0812ED98(cur_actor->unit, cur_action);
                    remaining = (s16)func_080C7EA4(cur_actor->unit, 0x15)
                                - remaining;
                    if (remaining < 0)
                        break;
                    cur_actor->unit->unknown_1c = remaining;
                }
                if (!func_080A39F8(seq, actor, actor->unknown_80, cur_actor,
                                   cur_x, cur_y, cur_action, data_0200F888[i],
                                   mode, previous, work, coin))
                    break;
                if (first) {
                    first = 0;
                    if (func_080A4274(seq, &state->selection,
                                      actor->unknown_80)) {
                        g_callbacks_0836D4B8[0](seq, sizeof(Sequence080A433C));
                        func_080A39F8(seq, actor, actor->unknown_80, cur_actor,
                                      cur_x, cur_y, cur_action,
                                      data_0200F888[i], mode, previous, work,
                                      coin);
                    }
                }
                if (original == 0xE9)
                    seq->flags |= 0x2000;
                if (original == 0x149)
                    seq->flags |= 0x4000;
                if (mode == 9)
                    seq->flags |= 8;
                if (mode == 11)
                    seq->flags |= 0x200;
                if (((seq->kind >= 7 && seq->kind <= 9) || seq->kind == 11)
                    && cur_action != 0x11 && cur_action != 0x130)
                    seq->count = 1;
                if (i + 1 < count && (cur_action == 0 || cur_action == 0xDF))
                    seq->flags |= 1;
                pending = first_pass;
                if (seq->count == 0)
                    seq->flags |= 0x20;
                if (i + 1 >= count && flag && state->unknown_26b8 == 0) {
                    func_08022854(work);
                    update_entry(&seq->entries[0], &state->selection,
                                 actor->unknown_80);
                    state->unknown_26b8 = func_080B3150(
                        actor, seq->entries[0].object->unit->x,
                        seq->entries[0].object->unit->y, data_0200F888[0]);
                    entry = find_entry(seq, seq->entries[0].object);
                    entry->unknown_1e = func_080B42D4(state->unknown_26b8);
                    work = func_08022840(0x1000);
                }
                if (seq->actor == actor && selection != 0xFF
                    && cur_action == action) {
                    seq->selection = selection;
                    func_0809920C(actor, selection);
                    func_0809915C(actor, selection);
                }
                result |= func_080A23B8(seq, actor, actor->unknown_80, pending,
                                        more, work, coin, animate);
                if (seq->actor == actor && selection != 0xFF)
                    func_0809915C(actor, selection);
                func_080A22F0(seq);
                if ((func_080C8280(seq->actor->unit)
                     || seq->entries[0].kind == 3) && i == 0)
                    count = 1;
                if (saved == 0 && (seq->entries[0].flags & 0x80))
                    marked++;
                if ((cur_action == 0 || cur_action == 0xDF) && i + 1 < count) {
                    more = 1;
                    previous = seq->entries[0].object;
                    linked |= func_080A8858(&seq->entries[0], 3);
                    seq->entries[0].conditions &= ~0x2000;
                    if (seq->entries[0].flags & 0x20)
                        flagged++;
                    if (flagged)
                        more = 2;
                } else if (linked) {
                    seq->entries[0].conditions |= 0x2000;
                }
                state->count++;
                if (cur_action != 0 && cur_action != 0xDF)
                    break;
                mode = 0;
            }
            if (flag)
                goto end;
            if (saved == 0) {
                data_0836D4BC[0](copy, seq, sizeof(Sequence080A433C));
                saved = copy;
                source = seq;
                first_pass = 0;
            }
        }

        animate = 1;
        next = &state->sequences[state->count];
        next->count = 0;
        moved = 0;
        for (j = index; j < saved->count && (saved->entries[j].flags & 0x200);
             j++) {
            moved = 1;
            saved->entries[j].flags &= ~0x200;
            source->count--;
            data_0836D4BC[0](&next->entries[next->count], &saved->entries[j],
                             sizeof(Entry080A433C));
            next->count++;
        }
        if (moved) {
            state->count++;
            data_0836D4BC[0](next, source, 0x20);
            if (next->actor == actor && selection != 0xFF) {
                next->selection = selection;
                func_0809920C(actor, selection);
                func_0809915C(actor, selection);
            }
            pending = 1;
            func_080A23B8(next, actor, actor->unknown_80, pending, more, work,
                          coin, animate);
            if (next->actor == actor && selection != 0xFF)
                func_0809915C(actor, selection);
            next->flags |= 8;
        }

        data_0200F890 = 1;
        do {
            if (index >= saved->count) {
                if (commands == 0 || commands->actor == 0)
                    goto end;
                switch (commands->type) {
                case 8:
                case 10:
                case 15:
                    if (commands->type != 15) {
                        if (func_080CD6A8(commands->actor->unit))
                            break;
                        if (func_080C8280(commands->source->unit))
                            break;
                    }
                    cur_x = commands->x;
                    cur_y = commands->y;
                    mode = commands->mode;
                    cur_actor = commands->actor;
                    count = func_0812F0D8(cur_actor->unit, data_0200F888);
                    if (count == 0) {
                        count = 1;
                        data_0200F888[0] = 0;
                    }
                    cur_action = commands->action;
                    func_08133B84(cur_actor->unit, commands->type);
                    data_0200F890 = 0;
                    break;
                case 11:
                    if (!func_080B4C90(commands->actor->unit,
                                       commands->source->unit, action, 0))
                        break;
                    /* fallthrough */
                case 1:
                case 2:
                case 3:
                case 12:
                case 14:
                    if (func_080C8280(commands->source->unit))
                        break;
                    if (func_080CD6A8(commands->actor->unit))
                        break;
                    cur_x = commands->x;
                    cur_y = commands->y;
                    mode = commands->mode;
                    cur_actor = commands->actor;
                    count = func_0812F0D8(cur_actor->unit, data_0200F888);
                    if (count == 0)
                        data_0200F888[0] = 0;
                    count = 1;
                    cur_action = commands->action;
                    func_08133B84(cur_actor->unit, commands->type);
                    data_0200F890 = 0;
                    animate = 0;
                    break;
                }
                commands++;
            } else {
                status = func_0812EA44(saved->actor->unit,
                                       saved->entries[index].object->unit,
                                       saved->resource);
                if (saved->entries[index].flags & 0x40)
                    status = 0;
                if (func_080CCD50(action, 0x11))
                    status = 0;
                switch (status) {
                case 10:
                    if (count > 1) {
                        if (marked == 0)
                            break;
                    } else if (!(saved->entries[index].flags & 0x80)) {
                        break;
                    }
                    /* fallthrough */
                case 8:
                    if (action != 0) {
                        if (!func_080CCD50(action, 0x1D))
                            break;
                        if (func_080CCD50(action, 0x11))
                            break;
                    }
                    /* fallthrough */
                case 15:
                    if (status == 15) {
                        if (action == 0)
                            break;
                        if (!(saved->entries[index].flags & 0x80)) {
                            Entry080A433C *entries = saved->entries;
                            Entry080A433C *target = &entries[index];
                            Actor080A433C *owner = saved->actor;
                            Actor080A433C *object = target->object;
                            s32 resource = saved->resource;
                            Entry080A433C *found = 0;
                            s32 k;

                            for (k = 0; k < state->count; k++) {
                                if (state->sequences[k].actor == owner
                                    && state->sequences[k].resource
                                           == resource) {
                                    found = find_entry(&state->sequences[k],
                                                       object);
                                    if (found != 0)
                                        break;
                                }
                            }
                            if (found == 0)
                                break;
                            if (!(found->flags & 0x80))
                                break;
                        }
                        if (!func_080CCD50(action, 0x1C))
                            break;
                        if (func_080CCD50(action, 0x11))
                            break;
                    }
                    out->actor = saved->entries[index].object;
                    out->x = actor->unit->x;
                    out->y = actor->unit->y;
                    switch (status) {
                    case 8:
                        out->mode = 4;
                        out->action = 0;
                        break;
                    case 10:
                        out->mode = 6;
                        out->action = 0;
                        break;
                    case 15:
                        out->mode = 12;
                        out->action = original;
                        break;
                    }
                    out->type = status;
                    out->source = actor;
                    out++;
                    index++;
                    continue;
                case 11:
                    if (action == 0)
                        break;
                    if (func_080CCD50(action, 0x11))
                        break;
                    if (!func_080CCD50(action, 0x1A))
                        break;
                    if (saved->entries[index].kind == 5)
                        break;
                    if (saved->kind == 9)
                        break;
                    if (saved->entries[index].flags & 0x40)
                        break;
                    out->actor = saved->entries[index].object;
                    out->x = actor->unit->x;
                    out->y = actor->unit->y;
                    out->mode = 7;
                    out->type = status;
                    out->source = actor;
                    out->action = action;
                    out++;
                    index++;
                    continue;
                case 1:
                case 2:
                case 3:
                    condition = unit_condition(
                        saved->entries[index].object->unit);
                    if (condition != 2)
                        break;
                    /* fallthrough */
                case 12:
                case 14:
                    if (action != 0) {
                        if (func_080CCD50(action, 0x11))
                            break;
                        if (status == 12 && !func_080CCD50(action, 0x1D))
                            break;
                    }
                    if ((status == 12 || status == 14)
                        && saved->entries[index].unknown_1e <= 0)
                        break;
                    if (status == 1
                        && func_080CD8B4(saved->entries[index].object->unit))
                        break;
                    if (status == 2
                        && func_080CDAAC(saved->entries[index].object->unit))
                        break;
                    if (status == 3
                        && func_080CD944(saved->entries[index].object->unit))
                        break;
                    if (status == 12
                        && func_080CD8CC(saved->entries[index].object->unit))
                        break;
                    if (status == 14
                        && func_080CD8E4(saved->entries[index].object->unit))
                        break;
                    switch (status) {
                    case 1:
                        out->action = 0x22;
                        break;
                    case 2:
                        out->action = 0x2A;
                        break;
                    case 3:
                        out->action = 0xEA;
                        break;
                    case 12:
                        out->action = 7;
                        break;
                    case 14:
                        out->action = 0x48;
                        break;
                    }
                    out->actor = saved->entries[index].object;
                    out->x = saved->entries[index].object->unit->x;
                    out->y = saved->entries[index].object->unit->y;
                    out->mode = 11;
                    out->type = status;
                    out->source = saved->entries[index].object;
                    out++;
                    index++;
                    continue;
                }
                switch (saved->entries[index].kind) {
                case 4:
                    mode = 3;
                    cur_x = cur_actor->unit->x;
                    cur_y = cur_actor->unit->y;
                    cur_actor = saved->entries[index].object;
                    cur_action = 0;
                    func_08133B84(cur_actor->unit, 6);
                    data_0200F890 = 0;
                    index++;
                    continue;
                case 3:
                    if (func_080CD6A8(saved->entries[index].object->unit))
                        break;
                    cur_x = cur_actor->unit->x;
                    cur_y = cur_actor->unit->y;
                    mode = 5;
                    cur_actor = saved->entries[index].object;
                    count = func_0812F0D8(cur_actor->unit, data_0200F888);
                    if (count == 0) {
                        count = 1;
                        data_0200F888[0] = 0;
                    }
                    saved->flags |= 4;
                    func_08133B84(cur_actor->unit, 7);
                    cur_action = 0;
                    data_0200F890 = 0;
                    index++;
                    continue;
                case 5:
                    source->count--;
                    if (func_080C8280(saved->entries[index].object->unit))
                        break;
                    seq = &state->sequences[state->count];
                    seq->kind = 8;
                    seq->count = 1;
                    seq->x = saved->entries[index].object->unit->x;
                    seq->y = saved->entries[index].object->unit->y;
                    data_0836D4BC[0](&seq->entries[0], &saved->entries[index],
                                     sizeof(Entry080A433C));
                    state->count++;
                    data_0200F890 = 0;
                    animate = 0;
                    cur_actor = actor;
                    cur_x = actor->unit->x;
                    cur_y = actor->unit->y;
                    cur_action = action;
                    mode = 9;
                    state->sequences[state->count].flags |= 8;
                    index++;
                    continue;
                }
                index++;
            }
        } while (data_0200F890);
    }

end:
    func_08022854(work);
    func_08022854(copy);
    if (buffer != 0)
        func_08022854(buffer);
    if (result == 0)
        func_080CDEEC(actor->unit, 0);
}
