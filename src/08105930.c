#include "ffta.h"

/* Target 0x08105930..0x08105D40, 1040 bytes including literal pools, 441
 * instructions.  The four-halfword initialiser is the ROM bytes at
 * 0x08149E54, after the two of func_0810533C at 0x08149E38 and 0x08149E3D.
 */

typedef u32 (*TaskCallback)(void *task, void *descriptor, void *payload);

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    u8 unknown_08[12];
    u16 kind;
    u16 flag;
} Request;

/* The record layout func_080DFD8C (src/080DFD8C.c) reads. */
typedef struct {
    u16 tick;
    u8 channels[2];
    u16 commands[2];
} SequenceEvent;

typedef struct {
    u32 unknown_00;
    s16 x;
    s16 y;
    u8 index;
    u8 flag;
    u8 variant;
    u8 ready;
    u8 count;
    u8 unknown_0D;
    u16 counter;
    void *actor;
    void *object;
    void *task;
    void *children[2];
    void *effect;
    void *outputs[3];
    void *opening;
    void *event;
    void *script;
    void *sequence_task;
    void *extra_script;
    SequenceEvent sequence;
} State;

/* The descriptor func_08105684 reads (src/08105684.c). */
typedef struct {
    u16 phase;
    u16 unknown_02;
    u32 unknown_04[4];
    u16 selector;
    u16 unknown_16;
    u32 unknown_18;
} SpawnDescriptor;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    u8 *ready;
    u32 unknown_0C[2];
    u16 index;
    u16 counter;
    u32 unknown_18;
} ChildDescriptor;

/* 12-byte records: two halfwords, a ROM source, a VRAM destination. */
typedef struct {
    u16 unknown_00;
    u16 unknown_02;
    const void *source;
    void *destination;
} ResourceRecord;

typedef void (*BufferInitializer)(void *destination, u32 size);

extern const ResourceRecord data_0839FBD8[];
extern const void *const data_0839FD64[];
extern const u8 data_088E9C70[];
extern const u8 data_088EA81C[];
extern const u8 data_0839FD84[];
extern const ResourceRecord data_0839FC08[];
extern const u8 data_0839FCC8[];
extern const SequenceEvent data_0839FDD0[];
extern const u8 data_084FE428[];
extern const SequenceEvent data_0839FDF0[];
extern BufferInitializer const g_callbacks_0836D4B8[];

extern void *func_080E03F8(void *, const void *, u8, u8, u32, void *);
extern void func_080D45D0(const void *, u8, u8, u8, u8);
extern void func_080D38B4(void);
extern void *func_080E05DC(void *);
extern u8 func_080DD494(void *);
extern void *func_080DD47C(void *);
extern void func_080DE10C(void *, u16);
extern void *func_080DE4B0(void *object, u8 *result, u8 mode, s8 event,
                           s8 repeat_count, u8 delay, u16 initial_delay,
                           void *parent);
extern void func_080DBDC8(void *, s16 *, s16 *);
extern void *func_080D6098(s16, s16, u16, u8, u16, void **, const void *,
                           void *);
extern void *func_080DFD8C(const SequenceEvent *, u8, u16, u16, void *);
extern void *func_080D6134(void *);
extern u8 func_080DD698(void *object, u16 mask);
extern void *func_080DD478(const void *);
extern s32 func_080C7EA4(const void *object, u32 selector);
extern void *func_080D5CC0(const void *, u16, s16, s16, s16, u8, u8, u8);
extern void *func_08011484(void *);
extern u8 func_080DB944(u32 selector, u32 value);
extern u8 func_080D8B4C(void);
extern void *func_08005B6C(TaskCallback callback, u16 payload_size,
                           void *descriptor, void *parent);
extern void func_080DBA50(void *);
extern u8 func_080D8858(void *, u16);
/* u8: the ROM narrows the result (lsls #24 at 0x08105D26); src/080E0570.c
 * returns u32, and a u32 view is 50 bytes off. */
extern u8 func_080E0570(void **, u16);
extern void *func_080DD4A4(void *, u8);
extern void *func_080E051C(void *);
extern u32 func_08105684(void *task, void *descriptor, void *payload);
extern u32 func_0810578C(void *task, void *descriptor, void *payload);

u32 func_08105930(void *task, Request *request, State *state)
{
    u8 mode;

    switch (request->phase) {
    case 0:
        state->index = request->kind + 0x11;
        state->flag = request->flag;
        state->object = request->object;
        mode = 4;
        if (state->flag)
            mode = 0;
        state->opening = func_080E03F8(state->object, data_0839FBD8, mode,
                                       0, 0, task);
        func_080D45D0(data_0839FD64[state->index], 6, 0, 0, 1);
        if (state->index != 6)
            func_080D45D0(data_088E9C70, 8, 1, data_0839FD84[state->index], 1);
        else
            func_080D45D0(data_088EA81C, 8, 1, data_0839FD84[state->index], 1);
        break;
    case 1:
        func_080D38B4();
        break;
    case 0x100:
        state->opening = func_080E05DC(state->opening);
        if (state->opening != 0)
            break;
        /* Two records per index: the index is doubled at 0x08105A4A before
         * the 12-byte scale (0x08105A4C-0x08105A50); `* 2` compiles 33
         * bytes differently. */
        state->opening = func_080E03F8(state->object,
                                       &data_0839FC08[state->index << 1], 2, 7,
                                       0, task);
        request->phase++;
        break;
    case 0x101:
        state->opening = func_080E05DC(state->opening);
        if (state->opening != 0)
            break;
        if (state->flag) {
            state->count = func_080DD494(state->object);
            state->ready = 1;
            request->phase = 0x107;
            break;
        }
        state->actor = func_080DD47C(state->object);
        func_080DE10C(state->actor, 0x3C);
        state->event = func_080DE4B0(state->actor, &state->ready, 2, -1,
                                     0, 0, 0, task);
        request->phase++;
        break;
    case 0x102:
        if (state->ready == 0)
            break;
        func_080DBDC8(state->actor, &state->x, &state->y);
        state->effect = func_080D6098(state->x, state->y, 0, 1, 3,
                                      state->outputs, data_0839FCC8, task);
        state->script = func_080DFD8C(data_0839FDD0, 2, 4, 0, task);
        request->phase++;
        break;
    case 0x103: {
        u16 ticks[4] = {58, 82, 270, 270};
        u8 kind;
        u16 value;

        state->effect = func_080D6134(state->effect);
        if (state->effect != 0)
            break;
        kind = 4;
        state->variant = 0;
        if (func_080DD698(state->object, 0x10)) {
            kind = 3;
            state->variant = 1;
        }
        value = func_080C7EA4(func_080DD478(state->actor), 0x15);
        while (value > 10)
            value -= 10;
        if (value == 3 || value == 5 || value == 7)
            kind += 2;
        state->outputs[0] = func_080D5CC0(data_084FE428, kind, state->x,
                                          state->y, 0x37F, 6, 1, 0);
        g_callbacks_0836D4B8[0](&state->sequence, sizeof(state->sequence));
        state->sequence.tick = ticks[kind - 3];
        state->sequence.commands[0] = 0x12A;
        state->sequence_task = func_080DFD8C(&state->sequence, 1, 4, 0, task);
        if (kind == 5 || kind == 6)
            state->extra_script = func_080DFD8C(data_0839FDF0, 5, 4, 0, task);
        request->phase++;
        break;
    }
    case 0x104:
        state->outputs[0] = func_08011484(state->outputs[0]);
        if (state->outputs[0] != 0)
            break;
        if (state->variant == 0)
            func_080DB944(2, 0);
        else
            func_080DB944(1, 0);
        request->phase++;
        break;
    case 0x105: {
        SpawnDescriptor spawn;

        if (func_080D8B4C())
            break;
        spawn.selector = state->index;
        state->task = func_08005B6C(func_08105684, 0x18, &spawn, task);
        func_080DBA50(state->event);
        state->event = 0;
        state->counter = 0x78;
        request->phase++;
        break;
    }
    case 0x106:
        if (--state->counter != 0)
            break;
        state->ready = 1;
        state->count = func_080D8858(state->object, 4);
        if (state->count == 0) {
            request->phase = 0x108;
            break;
        }
        request->phase++;
        break;
    case 0x107: {
        ChildDescriptor child;
        u8 spawn;
        u8 slot;

        func_080E0570(state->children, 2);
        /* The ROM keeps this flag: movs r1, #0 at 0x08105CAE, movs r1, #1
         * at 0x08105CB8 and its test at 0x08105CBA. */
        spawn = 0;
        if (state->ready) {
            state->ready = 0;
            spawn = 1;
        }
        if (!spawn)
            break;
        /* children[0] is read and tested at 0x08105CBE-0x08105CC4, before
         * the call at 0x08105CD6; the slot is used after the spawn. */
        slot = state->children[0] != 0;
        child.index = state->index;
        child.counter = state->counter;
        child.object = func_080DD4A4(state->object, state->counter);
        child.ready = &state->ready;
        state->children[slot] = func_08005B6C(func_0810578C, 0x40, &child,
                                              task);
        if (++state->counter == state->count)
            request->phase++;
        break;
    }
    case 0x108:
        state->task = func_080E051C(state->task);
        if (state->task != 0)
            break;
        if (func_080E0570(state->children, 2))
            request->phase = 2;
        break;
    }
    return 0;
}
