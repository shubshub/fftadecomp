#include "ffta.h"

/* Complete [0x080AA29C, 0x080AA892): 1526 bytes, including the 6-word
 * phase jump table at 0x080AA2CC and the middle literals. */

typedef struct {
    u8 unknown_00[8];
    s16 x;
    s16 y;
    s16 z;
    u8 unknown_0E[0x11];
    s8 direction;
    u8 unknown_20[0x10];
    u32 flags;
} Actor;

typedef struct {
    s32 velocity;
    s32 height;
    s32 destination;
} Motion;

typedef struct {
    Actor *actor;
    Motion motion;
    u8 unknown_10[0x12];
    s16 timer;
    u8 unknown_24[0x12];
    u16 animation;
    u8 unknown_38[6];
    s8 direction;
    u8 unknown_3F;
    u8 flags;
    u8 unknown_41[0xB3];
    s16 effect_x;
    s16 effect_y;
    s16 effect_z;
    u8 unknown_FA[2];
    u8 effect_flag;
    u8 effect_flag2;
    u8 unknown_FE[0x34];
    s8 step_x;
    s8 step_z;
    u8 unknown_134[2];
    s16 destination_x;
    s16 destination_z;
    u16 unknown_13A;
    u16 phase;
    u8 unknown_13E[0x4A];
    u8 mode;
} State;

extern void func_0809D66C(s8 direction, s8 *x, s8 *z);
extern void func_0809836C(Actor *actor, u16 animation, s8 direction, u16 command);
extern u8 func_080A9E6C(State *state, s32 distance);
extern s32 func_08099C34(Actor *actor);
extern void func_0809A570(Actor *actor, u32 clear, u32 set);
extern void func_080A8390(s8 first, s8 second, s8 *left, s8 *right);
extern void func_080A92E4(u16 mode, s16 x, s16 y, s16 z, u32 effect);
extern void func_08141570(s32 player, u16 song);
extern void func_080A7EC4(u16 command);
extern u32 func_08002804(void);
extern void func_080E2C00(const void *effect, s16 x, s16 y, s16 z, u8 argument, u8 status);
extern void func_08141520(u16 sound);

u32 func_080AA29C(State *state, Actor *target, u32 unused, const void *effect)
{
    Motion *motion;
    /* One flag for cases 1, 3 and 4: the ROM keeps it in r8 in all three
     * (0x080AA3E6, 0x080AA52A, 0x080AA6E8); case 5's flag is r2. */
    s32 busy;
    u8 moving;

    switch (state->phase) {
    case 0:
        state->flags |= 2;
        state->actor->flags &= ~1;
        func_0809D66C(state->direction, &state->step_x, &state->step_z);
        state->actor->x = (((target->x >> 5) - state->step_x) << 5) + 16;
        state->actor->z = (((target->z >> 5) - state->step_z) << 5) + 16;
        state->destination_x = (((target->x >> 5) - state->step_x * 4) << 5) + 16;
        state->destination_z = (((target->z >> 5) - state->step_z * 4) << 5) + 16;
        state->motion.destination = target->y << 8;
        state->motion.height = (target->y - 0x30) << 8;
        state->motion.velocity = 0x800;
        state->actor->y = state->motion.height >> 8;
        func_0809836C(state->actor, 3, state->direction, 0);
        state->step_x *= -1;
        state->step_z *= -1;
        state->phase = 1;
        break;
    case 1:
        motion = &state->motion;
        motion->height += motion->velocity;
        motion->velocity -= 0x99;
        if (motion->destination >= motion->height && motion->velocity <= 0) {
            motion->height = motion->destination;
            busy = 0;
        } else {
            busy = 1;
        }
        state->actor->y = state->motion.height >> 8;
        func_080A9E6C(state, 4);
        if (busy)
            break;
        func_0809836C(state->actor, 4, state->direction, 0);
        state->timer = 4;
        state->phase = 2;
        break;
    case 2:
        if (state->timer > 0) {
            state->timer--;
            break;
        }
        state->flags |= 2;
        state->actor->flags &= ~1;
        func_0809D66C(state->direction, &state->step_x, &state->step_z);
        state->destination_x = ((target->x >> 5) << 5) + 16;
        state->destination_z = ((target->z >> 5) << 5) + 16;
        state->motion.destination = target->y << 8;
        state->motion.velocity = 0x1800;
        state->actor->y = state->motion.height >> 8;
        func_0809836C(state->actor, 3, state->direction, 0);
        func_08141520(0x91);
        state->effect_x = state->actor->x;
        state->effect_y = state->actor->y;
        state->effect_z = state->actor->z;
        state->effect_flag = 3;
        state->effect_flag2 = 0;
        func_080E2C00(effect, state->effect_x, state->effect_y, state->effect_z,
                      state->effect_flag, state->effect_flag2);
        state->phase = 3;
        break;
    case 3:
        motion = &state->motion;
        motion->height += motion->velocity;
        motion->velocity -= 0x99;
        if (motion->destination >= motion->height && motion->velocity <= 0) {
            motion->height = motion->destination;
            busy = 0;
        } else {
            busy = 1;
        }
        state->actor->y = state->motion.height >> 8;
        func_080A9E6C(state, 4);
        if (busy)
            break;
        if (state->mode == 0) {
            func_080A92E4(0, target->x, target->y, target->z, 0x15);
            func_08141570(2, 0x8D);
        } else {
            s8 left;
            s8 right;

            func_080A7EC4(state->animation);
            func_0809836C(target, 5, target->direction, 0);
            func_0809A570(target, 0, 0x8000);
            func_080A8390(state->actor->direction, target->direction, &left, &right);
            if (left != 0)
                func_0809A570(target, 0, 0x200);
            if (right != 0)
                func_0809A570(target, 0, 0x400);
            state->effect_x = target->x;
            /* The ROM adds 8 to the remainder (0x080AA5F0) and then loads
             * and adds target->y (0x080AA5F2-0x080AA5F4), with no sign
             * extension between the call and the store, as for the same
             * step in src/080AB674.c and src/080AB358.c. */
            state->effect_y = (s16)((s16)func_08002804() % 9 + 8) + target->y;
            state->effect_z = target->z;
            state->effect_flag = 1;
            state->effect_flag2 = 0;
            func_080E2C00(effect, state->effect_x, state->effect_y, state->effect_z,
                          state->effect_flag, state->effect_flag2);
        }
        func_0809836C(state->actor, 6, state->direction, state->animation);
        state->motion.destination = (target->y - 0x60) << 8;
        state->motion.height = target->y << 8;
        state->motion.velocity = 0x800;
        state->actor->y = state->motion.height >> 8;
        state->step_x *= -1;
        state->step_z *= -1;
        state->phase = 4;
        break;
    case 4:
        if (state->step_x)
            state->actor->x += state->step_x * 2;
        if (state->step_z)
            state->actor->z += state->step_z * 2;
        motion = &state->motion;
        motion->height += motion->velocity;
        motion->velocity -= 0x99;
        if (motion->destination >= motion->height && motion->velocity <= 0)
            motion->height = motion->destination;
        state->actor->y = state->motion.height >> 8;
        busy = func_08099C34(state->actor);
        if (busy != 0)
            break;
        if (state->mode == 0) {
            func_080A92E4(0, target->x, target->y, target->z, 0x15);
            func_08141570(2, 0x8D);
        } else {
            s8 left;
            s8 right;

            func_080A7EC4(state->animation);
            func_0809836C(target, 5, target->direction, 0);
            func_0809A570(target, 0, 0x8000);
            func_080A8390(state->actor->direction, target->direction, &left, &right);
            if (left != 0)
                func_0809A570(target, 0, 0x200);
            if (right != 0)
                func_0809A570(target, 0, 0x400);
            state->effect_x = target->x - state->step_x * 16;
            state->effect_y = (s16)((s16)func_08002804() % 9 + 8) + target->y;
            state->effect_z = target->z - state->step_z * 16;
            state->effect_flag = 0;
            state->effect_flag2 = 0;
            func_080E2C00(effect, state->effect_x, state->effect_y, state->effect_z,
                          state->effect_flag, state->effect_flag2);
        }
        state->phase = 5;
        break;
    case 5:
        if (state->step_x)
            state->actor->x += state->step_x * 2;
        if (state->step_z)
            state->actor->z += state->step_z * 2;
        motion = &state->motion;
        motion->height += motion->velocity;
        motion->velocity -= 0x99;
        if (motion->destination >= motion->height && motion->velocity <= 0) {
            motion->height = motion->destination;
            moving = 0;
        } else {
            moving = 1;
        }
        state->actor->y = state->motion.height >> 8;
        if (!moving) {
            state->actor->flags |= 1;
            state->flags = 0;
            return 0;
        }
        break;
    }
    return 1;
}
