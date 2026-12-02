#include "ffta.h"
#include "control_flags.h"

// 0x080FC504 .. 0x080FC800: 764 bytes, including fourteen literal words.

typedef struct {
    s16 current;
    s16 remaining;
    s16 error;
    s16 step;
    s16 period;
    s16 distance;
} Interpolation080FC504;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *actor;
    u8 unknown_08[0x0e];
    u16 kind;
} Descriptor080FC504;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *actor;
    u8 unknown_08[0x0c];
    u16 index;
    u8 unknown_16[6];
} ChildDescriptor080FC504;

typedef struct {
    s16 x;
    s16 y;
    u8 skip;
    u8 ready;
    u8 variant;
    u8 facing;
    u8 count;
    u8 unknown_09;
    u8 timer;
    u8 unknown_0B;
    u16 index;
    u8 unknown_0E[2];
    void *sprite;
    void *script;
    void *children[2];
    void *coordinate_task;
    void *actor;
    void *intro;
    void *motion;
    void *effect;
    Interpolation080FC504 path_x;
    Interpolation080FC504 path_y;
} State080FC504;

extern const u8 data_0839D390[];
extern const void *const data_0839D388[];
extern const u8 data_0839D3E4[];
extern const void *const data_0839D3C4[];
extern const u16 data_0839D3CC[];
extern const u8 data_0894DA90[];
extern const u8 data_0839D3E8[];
extern const s8 data_08149D80[];
extern const s8 data_08149D84[];

extern void *func_081443FC(void *destination, const void *source, u32 bytes);
extern void *func_080DD47C(void *object);
extern u8 func_080DBC88(void *object);
extern void *func_080E03F8(void *wrapper, const void *data, u8 count,
                           u8 selector, const s16 *coordinates, void *parent);
extern void func_080D38B4(void);
extern void *func_080E05DC(void *object);
extern u8 func_080DD494(void *object);
extern void *func_080DDF68(void *object, void **output, u16 flags, u8 mode,
                           u8 *ready, const void *resource, u16 seventh,
                           u16 eighth, void *parent);
extern void func_080DBDC8(void *object, s16 *x, s16 *y);
extern void func_080D49FC(u8 kind, u8 mode, u16 option, s16 x, s16 y);
extern void *func_080D4B64(u8 kind, const void *data, u16 value, u8 mode);
extern void func_0800BDA4(void *sprite, u8 enabled);
extern void func_0800BE10(void *sprite, u8 enabled);
extern u32 func_080035A8(u8 layer);
extern void *func_080D3E9C(const void *data, void *parent);
extern void *func_080DFD8C(const void *data, u8 mode, u16 flags, u16 delay,
                           void *parent);
extern u8 func_080D8924(void *object, u8 first, u16 second, void *parent);
extern void func_080E0608(Interpolation080FC504 *state, s16 from, s16 to,
                          u16 duration);
extern u8 func_080E0690(Interpolation080FC504 *state);
extern void func_080E064C(Interpolation080FC504 *state);
extern u8 func_080E0570(void **tasks, int count);
extern void *func_080DD4A4(void *object, u8 index);
extern s32 func_080FC444(void *task, void *descriptor, void *payload);
extern void *func_08005B6C(s32 (*callback)(void *, void *, void *), int size,
                           void *descriptor, void *parent);
extern void *func_080D3F08(void *script);
extern void func_080D4D14(void *sprite, u32 value);

u32 func_080FC504(void *task, Descriptor080FC504 *descriptor,
                  State080FC504 *state)
{
    s8 offset_x[4];
    s8 offset_y[4];
    ChildDescriptor080FC504 child;
    u8 count;

    switch (descriptor->phase) {
    case 0:
        state->skip = descriptor->kind;
        state->actor = descriptor->actor;
        state->facing = func_080DBC88(func_080DD47C(state->actor));
        if (state->facing == 0 || state->facing == 3)
            state->variant = 0;
        else
            state->variant = 1;
        count = data_0839D390[state->variant];
        if (state->skip)
            count = 0;
        state->intro = func_080E03F8(state->actor,
                                     data_0839D388[state->variant], count, 1,
                                     0, task);
        break;
    case 1:
        func_080D38B4();
        break;
    case 0x100:
        state->intro = func_080E05DC(state->intro);
        if (state->intro)
            break;
        if (state->skip) {
            state->count = func_080DD494(state->actor);
            state->timer = 1;
            descriptor->phase = 0x102;
            break;
        }
        state->motion = func_080DDF68(state->actor, &state->coordinate_task,
                                      0x8007, 1, &state->ready,
                                      data_0839D3E4, 5, 0, task);
        state->index = 10;
        descriptor->phase++;
        break;
    case 0x101:
        func_081443FC(offset_x, data_08149D80, sizeof(offset_x));
        func_081443FC(offset_y, data_08149D84, sizeof(offset_y));
        if (state->ready == 0)
            break;
        if (state->index) {
            if (--state->index)
                break;
        }
        func_080DBDC8(state->coordinate_task, &state->x, &state->y);
        func_080D49FC(0, 2, 0, state->x, state->y);
        state->sprite = func_080D4B64(0, data_0839D3C4[state->variant],
                                      data_0839D3CC[state->variant], 6);
        func_0800BDA4(state->sprite, 1);
        if (state->facing > 1)
            func_0800BE10(state->sprite, 1);
        {
            u32 mask = func_080035A8(2);
            u16 flags = g_control_flags_03000940.display;

            flags |= mask;
            g_control_flags_03000940.display = flags;
        }
        state->script = func_080D3E9C(data_0894DA90, task);
        state->effect = func_080DFD8C(data_0839D3E8, 1, 4, 0, task);
        state->count = func_080D8924(state->actor, 0, 0x14, task);
        if (state->count == 0) {
            descriptor->phase = 0x103;
            break;
        }
        func_080E0608(&state->path_x, state->x,
                      offset_x[state->facing] + state->x, 0x14);
        func_080E0608(&state->path_y, state->y,
                      offset_y[state->facing] + state->y, 0x14);
        state->timer = 0x14;
        descriptor->phase++;
        break;
    case 0x102:
        if (!func_080E0690(&state->path_x)) {
            func_080E064C(&state->path_x);
            func_080E064C(&state->path_y);
            func_0800BC08(0, state->path_x.current, state->path_y.current);
        }
        func_080E0570(state->children, 2);
        if (--state->timer)
            break;
        child.index = state->index;
        child.actor = func_080DD4A4(state->actor, state->index);
        state->children[state->index] = func_08005B6C(func_080FC444, 0x24,
                                                    &child, task);
        state->timer = 0x1E;
        if (++state->index == state->count)
            descriptor->phase++;
        break;
    case 0x103:
        if (!func_080E0570(state->children, 2))
            break;
        state->script = func_080D3F08(state->script);
        if (state->script)
            break;
        g_control_flags_03000940.display &= ~func_080035A8(2);
        func_080D4D14(state->sprite, 0);
        state->sprite = 0;
        descriptor->phase = 2;
        break;
    }
    return 0;
}
