#include "ffta.h"

/* Complete target [0x0808FA98, 0x080901A8): 1808 bytes, 899 instructions,
   including a ten-entry jump table and literal pools.

   The banner of a battle notice: it slides in from the right with a wavy
   scanline offset and a fading blend, waits for a timer or an A/B press,
   then waves out and slides off to the right, leaving a blinking trail. */

typedef struct {
    u8 unknown_00[5];
    u8 x;
    u8 z;
} OwnerPosition;

typedef struct {
    u32 unknown_00;
    const OwnerPosition *position;
} Owner;

typedef struct {
    u8 unknown_00[8];
    s16 x, y, z;
} Unit;

typedef struct {
    s16 x, y;
    s16 timer;
    u16 unknown_06;
} Trail;

typedef struct { u16 current, depth, stack[34]; } Phase;

typedef struct {
    s16 lines[161];
    u16 order[32];
    u16 count;
    u16 timer;
    u8 flags;
    Trail trails[32];
    u8 blink;
    u8 leaving;
    s16 x, y;
    u8 visible;
    void *resource;
    u8 unknown_294[0x38];
    Owner *owner;
    u8 *context;
    u8 unknown_2D4[8];
    const void *window;
    Phase phase;
} OverlayState;

#define PushState(phase) ((phase)->stack[(phase)->depth++] = (phase)->current)
#define PopState(phase) ((phase)->current = (phase)->stack[--(phase)->depth])

/* Leave a trail at (x, y) in a free slot, unless a live trail is already
   there.  The ROM has this block twice, once in each arm of the movement
   (0x0808FAC2, 0x0808FBC4).  count is a parameter: its loops compare with
   cmp #0x20; blt (0x0808FB02, 0x0808FB18, 0x0808FC04, 0x0808FC18), where a
   literal 32 gives cmp #0x1f; ble. */
static inline void AddTrail(Trail *trails, s32 count, s16 x, s16 y)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if (trails[i].timer != 0 && trails[i].x == x && trails[i].y == y)
            return;
    }
    for (i = 0; i < count; i++) {
        if (trails[i].timer == 0) {
            trails[i].x = x;
            trails[i].y = y;
            trails[i].timer = 24;
            return;
        }
    }
}

/* Number the wave's lines from the top of the band down.  The ROM has this
   block twice (0x0808FDFC, 0x0809004A), each comparing with cmp #0x20; blt
   (0x0808FE14, 0x08090062) as for AddTrail's count. */
static inline void InitOrder(u16 *order, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++, order++)
        *order = i + 0x60;
}

extern s32 abs(s32 value);
extern void func_08022854(void *allocation);
extern u8 *func_080920DC(s32 value);
extern void *func_08096D7C(void);
extern Unit *func_0809966C(void *context);
extern u8 func_0801CC18(u8 x, u8 y);
extern void func_08096F3C(s16 x, s16 y, s16 z);
extern u32 func_08096F7C(void);
extern void func_0809209C(void *context);
extern void func_08141520(u16 sound);
extern void func_080920BC(void *context);
extern void func_08000D90(u32 channel);
extern void func_08092210(void);
extern void func_08001F34(const void *graphic, s32 x, s32 y, u32 a4,
                          u32 a5, u32 a6, u32 a7, u32 a8, u32 a9,
                          u32 a10, u32 a11);

u8 func_0808FA98(void *object, u16 first, u16 second)
{
    OverlayState *state = object;
    s32 i, j;

    if (state->visible) {
        if (!state->leaving) {
            s32 dx, dy, sx, sy;

            AddTrail(state->trails, 32, state->x, state->y);
            dx = 0x18 - state->x;
            dy = 0x60 - state->y;
            if (dx != 0 || dy != 0) {
                sx = dx / 8;
                sy = dy / 8;
                if (sx == 0 && dx != 0)
                    sx = dx / abs(dx);
                if (sy == 0 && dy != 0)
                    sy = dy / abs(dy);
                state->x += sx;
                state->y += sy;
            }
        } else {
            s32 dx, dy, sx, sy;

            AddTrail(state->trails, 32, state->x, state->y);
            dx = state->x - 0x18;
            dy = state->y - 0x60;
            if (state->x < -64 || state->y < -64 || state->x > 239 ||
                state->y > 159) {
                state->visible = 0;
            } else {
                if (dx <= 0)
                    dx = 1;
                sx = dx / 4;
                sy = dy / 4;
                if (sx == 0 && dx != 0)
                    sx = dx / abs(dx);
                if (sy == 0 && dy != 0)
                    sy = dy / abs(dy);
                state->x += sx;
                state->y += sy;
            }
        }
    }

    switch (state->phase.current) {
    case 0: {
        Unit *unit;
        s32 line;

        func_08022854(state->resource);
        state->resource = 0;
        state->context = func_080920DC(0);
        for (line = 0; line < 160; line++)
            func_08092084(state->context, line, 0, 16);
        state->count = 0;
        for (line = 0; line < 161; line++)
            state->lines[line] = 0x40;
        unit = func_0809966C(func_08096D7C());
        /* BUG: the fallback for "no unit" tests the state pointer instead of
           the unit (0x0808FD66: cmp r6, #0), so it is dead code (the compiler
           folds state->owner to the fixed address 0x2CC in it), and a NULL
           unit from func_0809966C is dereferenced below. */
#ifdef BUGFIX
        if (!unit) {
#else
        if (!state) {
#endif
            func_08096F3C(state->owner->position->x * 32 + 16,
                          func_0801CC18(state->owner->position->x,
                                        state->owner->position->z) << 4,
                          state->owner->position->z * 32 + 16);
        } else {
            func_08096F3C(unit->x, unit->y, unit->z);
        }
        state->phase.current = 1;
        break;
    }
    case 1:
        if (func_08096F7C())
            break;
        func_0809209C(state->context);
        state->visible = 1;
        state->x = 0xF0;
        state->y = 0x60;
        func_08141520(0x98);
        state->phase.current = 2;
        break;
    case 2:
        InitOrder(state->order, 32);
        state->count = 0;
        for (i = 0x60; i < 0x80; i++)
            state->lines[i] = (i & 1) ? 0x40 : -0x40;
        state->timer = 0x60;
        state->phase.current = 4;
        PushState(&state->phase);
        state->phase.current = 3;
        PushState(&state->phase);
        state->phase.current = 8;
        break;
    case 8:
    case 9: {
        s32 settled = 0;
        s32 n;

        for (n = 0; n < state->count; n++) {
            s32 line = state->order[n];
            s32 step = abs(state->lines[line]) / 4;
            s32 level;
            u8 alpha;

            if (state->phase.current == 9) {
                if (state->flags & 1) {
                    if (step == 0) {
                        if (line & 1)
                            state->lines[line]--;
                        else
                            state->lines[line]++;
                    } else {
                        step = -step;
                    }
                } else {
                    if (step == 0)
                        state->lines[line]--;
                    else
                        step = -step;
                }
            } else {
                if (step == 0)
                    step = 1;
            }
            if (state->lines[line] < 0) {
                state->lines[line] += step;
                if (state->lines[line] > 0)
                    state->lines[line] = 0;
            }
            if (state->lines[line] > 0) {
                state->lines[line] -= step;
                if (state->lines[line] < 0)
                    state->lines[line] = 0;
            }
            if (abs(state->lines[line]) > 63) {
                if (state->lines[line] < 0)
                    state->lines[line] = -64;
                else
                    state->lines[line] = 64;
            }
            level = (64 - abs(state->lines[line])) / 4;
            alpha = level;
            func_08092084(state->context, line, alpha, 16 - level);
            if (state->phase.current == 9) {
                if (alpha == 0)
                    settled++;
            } else {
                if (state->lines[line] == 0)
                    settled++;
            }
        }
        if (state->count < 32) {
            state->count++;
            break;
        }
        if (settled >= 32)
            PopState(&state->phase);
        break;
    }
    case 3:
        if (state->timer != 0)
            state->timer--;
        if (state->timer == 0)
            PopState(&state->phase);
        else if (first & 3)
            PopState(&state->phase);
        break;
    case 4:
        InitOrder(state->order, 32);
        state->count = 0;
        state->flags |= 1;
        func_08141520(0x9A);
        state->leaving = 1;
        state->phase.current = 5;
        PushState(&state->phase);
        state->phase.current = 9;
        break;
    case 5:
        func_080920BC(state->context);
        func_08000D90(3);
        state->phase.current = 6;
        break;
    case 6:
        func_08092210();
        state->phase.current = 7;
        break;
    case 7:
        return 0;
    }

    for (i = 0; i < 32; i++) {
        if (state->trails[i].timer)
            state->trails[i].timer--;
    }
    if (state->visible)
        func_08001F34(state->window, state->x, state->y, 0, 0, 0, 0, 0, 0, 0,
                      6);
    state->blink ^= 1;
    if (state->blink) {
        for (j = 0; j < 32; j++) {
            if (state->trails[j].timer)
                func_08001F34(state->window, state->trails[j].x,
                              state->trails[j].y, 0, 0, 0, 0, 0, 0, 0, 6);
        }
    }
    return 1;
}
