#include "ffta.h"
#include "control_flags.h"

// Complete [0x080BA8E4, 0x080BAB8E): 682 bytes, 294 instructions.
// Steps a unit's rise-and-fade sequence through its step queue.

typedef struct Owner080BA8E4 {
    u8 unknown_00[0xF8];
    u8 direction;
} Owner080BA8E4;

typedef struct Object080BA8E4 {
    Owner080BA8E4 *owner;
    u8 unknown_04[4];
    s16 x;
    s16 y;
    s16 z;
    u8 unknown_0E[0x11];
    s8 direction;
    u8 unknown_20[0x10];
    u32 flags;
    u8 unknown_34[0x20];
    void *sprite;
} Object080BA8E4;

typedef struct State080BA8E4 {
    void *source;
    u8 unknown_04[4];
    Object080BA8E4 *object;
    u8 unknown_0C[2];
    s16 timer;
    s16 target;
    u8 unknown_12[2];
    void *handle;
    u8 done;
    u8 unknown_19[3];
    u16 current;
    u16 count;
    u16 steps[8];
} State080BA8E4;

extern void (*data_08394034[])(void *, s32, s32, s32, s32, s32);
extern void func_08096F3C(s16 x, s16 y, s16 z);
extern u32 func_08096F7C(void);
extern void func_0809836C(void *object, u16 action, s8 value, u16 option);
extern void func_0809A298(void *object, u16 value, s8 layer);
extern void func_08141520(u16 sound);
extern void *func_08091AC8(void *source);
extern u8 func_08091BB0(void *handle);
extern void func_08092230(void *handle);

static inline void push_step(State080BA8E4 *state)
{
    state->steps[state->count++] = state->current;
}

static inline void next_step(State080BA8E4 *state)
{
    state->current = state->steps[--state->count];
}

u32 func_080BA8E4(State080BA8E4 *state)
{
    switch (state->current) {
    case 0:
        func_08096F3C(state->object->x, state->object->y, state->object->z);
        state->current = 1;
        break;
    case 1:
        if (!func_08096F7C())
            next_step(state);
        break;
    case 2:
        g_control_flags_03000940.bldcnt_lo = 0x40;
        g_control_flags_03000940.bldcnt_hi = 0x3F;
        g_control_flags_03000940.bldalpha_lo = 0;
        g_control_flags_03000940.bldalpha_hi = 0x10;
        state->timer = 0;
        func_0809836C(state->object, 3, 0, 0);
        state->object->flags &= ~5;
        state->target = state->object->y;
        state->object->y += 0x50;
        data_08394034[0](state->object->sprite, 1, 0, 0, 0, 0);
        func_08141520(200);
        state->current = 3;
        break;
    case 3: {
        s32 faded = 0;
        s32 distance;
        s32 step;

        if (++state->timer > 1) {
            state->timer = 0;
            if (g_control_flags_03000940.bldalpha_lo < 16)
                g_control_flags_03000940.bldalpha_lo++;
            else if (g_control_flags_03000940.bldalpha_hi != 0)
                g_control_flags_03000940.bldalpha_hi--;
            else {
                data_08394034[0](state->object->sprite, 0, 0, 0, 0, 0);
                g_control_flags_03000940.bldcnt_lo = 0;
                faded = 1;
            }
        }
        distance = state->target - state->object->y;
        step = distance / 8;
        if (step == 0 && distance != 0)
            step = distance / (distance < 0 ? -distance : distance);
        state->object->y += step;
        if ((step < 0 ? -step : step) <= 0 && !(state->done & 1)) {
            func_0809836C(state->object, 4, 0, 0);
            state->done |= 1;
        }
        if (step == 0 && faded) {
            state->current = 4;
            state->timer = 0;
        }
        break;
    }
    case 4:
        if (++state->timer > 7) {
            state->timer = 0;
            state->object->direction++;
            if (state->object->direction > 3) {
                state->object->direction = 0;
                func_0809836C(state->object, 8, state->object->direction, 0);
                state->current = 5;
            } else {
                func_0809836C(state->object, 9, state->object->direction, 0);
            }
        }
        break;
    case 5:
        if (++state->timer > 3) {
            func_08141520(0x87);
            func_0809A298(state->object, 0x3C, 0);
            state->current = 8;
            push_step(state);
            state->current = 9;
            push_step(state);
            state->current = 6;
        }
        break;
    case 6:
        state->handle = func_08091AC8(state->source);
        state->current = 7;
        break;
    case 7:
        if (!func_08091BB0(state->handle)) {
            func_08092230(state->handle);
            next_step(state);
        }
        break;
    case 9:
        func_0809836C(state->object, 0, state->object->direction, 0);
        state->object->owner->direction = state->object->direction;
        next_step(state);
        break;
    case 8:
        return 0;
    }
    return 1;
}
