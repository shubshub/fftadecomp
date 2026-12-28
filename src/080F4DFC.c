/* Target: complete [0x080F4DFC, 0x080F5206), 1034 bytes: 451 instructions,
 * fifteen literal words and six zero alignment halfwords between the cases. */
#include "ffta.h"

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    u8 unknown_08[12];
    s16 id;
    u16 flag;
} Descriptor080F4DFC;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    void *anchor;
    u32 unknown_0c[2];
    u16 mode;
    u16 delay;
    u32 unknown_18;
} Descriptor080F5710;

typedef struct {
    s8 x;
    s8 height;
    s8 y;
    s8 unknown_03;
} Position080F4DFC;

typedef struct {
    u8 unknown_00[4];
    u8 kind;
    u8 flag;
    u8 ready;
    u8 unknown_07;
    u8 count;
    u8 index;
    u8 delay;
    u8 unknown_0b;
    u16 countdown;
    u16 unknown_0e;
    Position080F4DFC positions[4];
    u8 unknown_20[4];
    void *coordinate_child;
    void *resource_child;
    void *tasks[4];
    void *overlay_task;
    void *output;
    void *object;
    void *setup_child;
    void *output_child;
    void *children[4];
    void *record_child;
} State080F4DFC;

extern const u8 data_0839B1F0[];
extern const u8 data_0839B214[];
extern const u8 data_0839B22C[];
extern const u8 data_0839B240[];
extern const u8 data_0839B244[];
extern const u8 data_0839B248[];
extern const u8 data_0839B250[];
extern const u8 data_0839B258[];
extern const u8 data_0839B268[];
extern const u8 data_088EAA30[];
extern const u8 data_0894A9C8[];

extern void *func_080E03F8(void *, const void *, u8, u8, const s16 *, void *);
extern void func_080D38B4(void);
extern void *func_080E05DC(void *);
extern void func_080D45D0(const void *record, u8 slot, u8 bank, u8 first,
                          u8 count);
extern void *func_080DDF68(void *, void **, u16, u8, u8 *, const void *, u16,
                           u16, void *);
extern void func_080DBDC8(void *, s16 *, s16 *);
extern void *func_080D6098(s16, s16, u16, u8, u16, void *, const void *,
                           void *);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void *func_080D6134(void *);
extern void func_080DE3BC(void *, u8);
extern void func_080DBA50(void *);
extern void *func_080DE4F4(void *, u32, u8 *, const void *, u32, u32, void *);
extern void func_080DBD78(void *source, s16 *x, s16 *height, s16 *y);
extern u8 func_080D8708(u8 origin_x, u8 origin_y, Position080F4DFC *output,
                        u8 pattern, u8 max_difference, u16 flags);
extern void *func_080DD6B8(s8 x, s8 y);
extern void func_080DE268(void *object);
extern u8 func_080D8D08(const Position080F4DFC *position);
extern u32 func_080F4C6C(void *, Descriptor080F5710 *, void *);
extern int func_080F4A70(void *, Descriptor080F5710 *, void *);
extern void *func_08005B6C(void *callback, u16 size,
                           Descriptor080F5710 *descriptor, void *owner);
extern void *func_080D4724(const void *, void *, u16);
extern u8 func_080E0570(void **, u16);
extern void *func_080E051C(void *);
extern void *func_080D4774(void *);
extern u8 func_080D8858(void *, u16);
extern void *func_080DD4A4(void *, u8);
extern void *func_080DCFE4(void *, const void *, u8, u16, u16, void *, s16);
extern u8 func_080DE1F0(void *);
extern void *func_080DBA5C(void *);

u32 func_080F4DFC(void *task, Descriptor080F4DFC *descriptor,
                  State080F4DFC *state)
{
    u8 mode;

    switch (descriptor->phase) {
    case 0:
        state->kind = 0;
        if (descriptor->id == 0x13F)
            state->kind = 1;
        else if (descriptor->id == 0x154)
            state->kind = 2;
        state->flag = descriptor->flag;
        state->object = descriptor->object;
        mode = 3;
        if (state->flag)
            mode = 0;
        state->setup_child = func_080E03F8(state->object, data_0839B1F0,
                                           mode, 0, 0, task);
        break;
    case 1:
        func_080D38B4();
        break;
    case 0x100:
        state->setup_child = func_080E05DC(state->setup_child);
        if (state->setup_child)
            break;
        /* The ROM keeps both tests (cmp r1, #1 at 0x080F4ECA, cmp r1, #2 at
         * 0x080F4EE4) and both calls with the same arguments (0x080F4ED8,
         * 0x080F4EF4), each with its own pool word for data_088EAA30. */
        if (state->kind == 1)
            func_080D45D0(data_088EAA30, 6, 1, 3, 1);
        else if (state->kind == 2)
            func_080D45D0(data_088EAA30, 6, 1, 3, 1);
        if (state->flag) {
            state->delay = 1;
            descriptor->phase = 0x104;
        } else {
            state->output_child = func_080DDF68(state->object, &state->output,
                0x90, 1, &state->ready, data_0839B240, 0, 0, task);
            descriptor->phase++;
        }
        break;
    case 0x101: {
        s16 x, y;

        if (!state->ready)
            break;
        if (state->kind == 2) {
            state->countdown = 12;
            descriptor->phase++;
            break;
        }
        func_080DBDC8(state->output, &x, &y);
        state->coordinate_child = func_080D6098(x, y, 0, 1, 1,
            state->unknown_20, data_0839B214, task);
        state->record_child = func_080DFD8C(data_0839B248, 1, 4, 0, task);
        descriptor->phase++;
        break;
    }
    case 0x102: {
        s16 x, height, y;
        u8 i;

        if (state->kind == 2 && state->countdown) {
            state->countdown--;
            break;
        }
        state->coordinate_child = func_080D6134(state->coordinate_child);
        if (state->coordinate_child)
            break;
        func_080DE3BC(state->output, 0);
        func_080DBA50(state->output_child);
        state->output_child = func_080DE4F4(state->output, 1, &state->ready,
                                            data_0839B244, 0, 0, task);
        func_080DBD78(state->output, &x, &height, &y);
        func_080D8708(x, y, state->positions, 0, 2, 1);
        for (i = 0; i < 4; i++) {
            void *unit = func_080DD6B8(state->positions[i].x,
                                       state->positions[i].y);
            if (unit)
                func_080DE268(unit);
        }
        state->countdown = 44;
        descriptor->phase++;
        break;
    }
    case 0x103: {
        Descriptor080F5710 child;
        u8 i;

        if (--state->countdown)
            break;
        if (state->kind == 0)
            state->record_child = func_080DFD8C(data_0839B250, 1, 4, 0, task);
        else if (state->kind == 1)
            state->record_child = func_080DFD8C(data_0839B258, 2, 4, 0, task);
        else if (state->kind == 2)
            state->record_child = func_080DFD8C(data_0839B268, 2, 4, 0, task);
        for (i = 0; i < 4; i++) {
            if (func_080D8D08(&state->positions[i])) {
                child.mode = i;
                child.object = &state->positions[i];
                state->tasks[i] = func_08005B6C(func_080F4C6C, 0x18, &child,
                                                task);
            }
        }
        if (state->kind) {
            child.object = state->output;
            state->overlay_task = func_08005B6C(func_080F4A70, 0x30, &child,
                                                task);
        }
        state->resource_child = func_080D4724(data_0894A9C8, task, 0);
        descriptor->phase++;
        break;
    }
    case 0x104:
        if (!func_080E0570(state->tasks, 4))
            break;
        state->overlay_task = func_080E051C(state->overlay_task);
        if (state->overlay_task)
            break;
        state->resource_child = func_080D4774(state->resource_child);
        if (state->resource_child)
            break;
        state->count = func_080D8858(state->object, 0);
        if (!state->count) {
            descriptor->phase = 2;
            break;
        }
        state->delay = 1;
        descriptor->phase++;
        break;
    case 0x105: {
        void *object;
        u32 parity;
        u16 flags;

        if (--state->delay)
            break;
        object = func_080DD4A4(state->object, state->index);
        parity = state->index & 1;
        flags = parity ? 4 : 2;
        state->children[state->index] = func_080DCFE4(object, data_0839B22C,
            12 - parity, 0, flags | 8, task, 0);
        state->delay = 40;
        state->index++;
        if (state->index == state->count)
            descriptor->phase++;
        break;
    }
    case 0x106: {
        u8 complete;
        u8 i;

        if (!func_080DE1F0(state->output))
            break;
        complete = 1;
        for (i = 0; i < 4; i++) {
            state->children[i] = func_080DBA5C(state->children[i]);
            if (state->children[i])
                complete = 0;
        }
        if (complete)
            descriptor->phase = 2;
        break;
    }
    }
    return 0;
}
