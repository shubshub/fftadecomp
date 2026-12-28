#include "ffta.h"

/* Target 0x080F9B14, complete [0x080F9B14, 0x080FA382), 2158 bytes.
 * The child callback that func_080FA384 starts through func_08005B6C with a
 * 0x1DC-byte state.  It reads two positions (from the descriptor's object
 * and from its unit), builds a sprite with three parts, runs it along a
 * motion between them and a drop of 0xD0 below either end, and reports
 * through descriptor->finished. */

typedef struct {
    s16 x;
    s16 y;
    s16 z;
} Coordinates080F9B14;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    u8 *finished;
    u8 unknown_0C[8];
    u16 flag;
    u16 unknown_16;
    u32 unknown_18;
} Descriptor080F9B14;

typedef struct {
    u16 duration;
    u16 timer;
    u8 flag;
    s8 direction;
    u8 ready;
    u8 unknown_07;
    u8 *finished;
    void *sprite;
    void *parts[3];
    void *halves[2];
    s16 curve[20];
    s16 path_x[60];
    s16 path_y[60];
    s16 path_z[60];
    Coordinates080F9B14 to;
    Coordinates080F9B14 from;
    void *object;
    void *unit;
    void *effect;
    void *drop;
    void *motion;
    void *sound;
    u8 unknown_1D8[4];
} State080F9B14;

extern const u16 data_0839C7F0[3];
extern const u16 data_0839C7F6[3];
extern const u16 data_0839C7FC[3];
extern const u8 data_0839C7C8[];
extern const u8 data_0839C7CC[];
extern const u8 data_0839C7D0[];
extern const u8 data_085011A8[];
extern const u8 data_08507424[];
extern const u8 data_088EB5B0[];

extern u32 func_08141898(u32 value);
extern s32 func_08141870(s32 numerator, s32 denominator);
extern void *func_080DD47C(void *object);
extern void func_080D8B7C(void *object, s16 *x, s16 *y, s16 *z);
extern void *func_080DC34C(void *source, u8 layer, s16 x, s16 y, s16 z,
                           u8 palette);
extern void func_08010884(void *object, u8 hidden);
extern void func_0801115C(void *object, u8 enabled);
extern void func_080111A8(void *object, u8 enabled);
extern s8 func_080DBC88(void *object);
extern void func_080DE10C(void *object, u16 command);
extern void *func_080D6238(void *scene, const Coordinates080F9B14 *from,
                           const Coordinates080F9B14 *to, u16 delay,
                           u16 duration, s16 *x, s16 *y, s16 *z,
                           u16 behavior, void *parent);
extern void *func_080D6284(void *object, Coordinates080F9B14 *start,
                           Coordinates080F9B14 *end, u16 delay,
                           s16 *x_curve, s16 *y_curve, s16 *z_curve,
                           u16 flags, void *parent);
/* u8, as every merged caller declares them: the ROM narrows both results
 * (lsls #24 at 0x080F9DE0, 0x080F9DF4, 0x080F9FEA; 0x080FA1F4, 0x080FA2F4),
 * where src/080D63C8.c and src/080D6478.c return u32. */
extern u8 func_080D63C8(void *motion);
extern u8 func_080DE1F0(void *object);
extern void func_080D659C(void *motion, void **part, u16 value);
extern u32 func_080D5C20(void *motion);
extern void func_080DBEB4(void *object, u8 visible);
extern void *func_080DFD8C(const void *events, u8 count, u16 flags,
                           u16 delay, void *parent);
extern void *func_080D6530(void *motion);
extern s32 func_0809D6BC(s8 dx, s8 dy);
extern void func_080DBC90(void *object, s8 value);
extern void *func_080DDF68(void *group, void **out, u16 command, u8 count,
                           u8 *finished, const void *entries, u16 flags,
                           u16 delay, void *parent);
extern u8 func_080D8CD4(void *object);
/* s16 coordinates here and for func_080D5E80, u16 in src/080107D4.c and
 * src/080D5E80.c: the ROM passes both functions sign-extended halfwords
 * (0x080F9F8E-0x080F9F96, 0x080FA092-0x080FA09A). */
extern void func_080107D4(void *object, s16 x, s16 y, s16 z);
extern u8 func_080D8B4C(void);
extern void func_080DC414(void *source, void *destination, u8 palette);
extern void *func_080D5E80(const void *data, u16 index, s16 x, s16 y, s16 z,
                           u16 tile, u8 palette);
extern u16 func_080DD488(void *object);
extern void func_080D45D0(const void *rows, u8 index, u8 bank, u8 first,
                          u8 count);
extern u8 func_08011128(void *object);
extern void func_08011118(void *object, u8 value);
extern u8 func_08011130(void *object);
extern void func_08011120(void *object, u8 value);
extern void func_08011058(void *object, s16 value);
extern u8 func_080D6478(void *motion);
extern void func_08011428(void *object);
extern void func_080DE3BC(void *object, u8 enabled);
extern void func_080DBA50(void *object);
extern void *func_080DE4F4(void *object, u8 count, u8 *finished,
                           const void *entries, u16 unused, u16 delay,
                           void *parent);
extern void func_080D5F74(void **objects, u16 count);
extern void func_080DE33C(void *object, s8 value, u8 option);

u32 func_080F9B14(void *task, Descriptor080F9B14 *descriptor,
                  State080F9B14 *state)
{
    switch (descriptor->phase) {
    case 0:
        state->object = descriptor->object;
        state->finished = descriptor->finished;
        state->flag = descriptor->flag;
        state->unit = func_080DD47C(state->object);
        func_080DBD5C(state->unit, &state->to.x, &state->to.y,
                      &state->to.z);
        state->to.y -= 0x10;
        func_080D8B7C(state->object, &state->from.x, &state->from.y,
                      &state->from.z);
        state->from.y -= 0x10;
        *state->finished = 0;
        break;
    case 0x100: {
        u8 i;

        state->sprite = func_080DC34C(state->unit, 2, state->to.x,
                                      state->to.y, state->to.z, 0xFF);
        func_08010884(state->sprite, 1);
        func_0801115C(state->sprite, 0);
        for (i = 0; i < 3; i++) {
            state->parts[i] = func_080DC34C(state->unit, 2, state->to.x,
                                            state->to.y, state->to.z, 0xFF);
            func_08010884(state->parts[i], 1);
            func_0801115C(state->parts[i], 0);
            func_080111A8(state->parts[i], 1);
        }
        state->direction = func_080DBC88(state->unit);
        func_080DE10C(state->unit, 0xA0);
        descriptor->phase++;
        break;
    }
    case 0x101: {
        s16 dx = state->to.x - state->from.x;
        s16 dy = state->to.y - state->from.y;
        s16 dz = state->to.z - state->from.z;
        u32 squared;
        u16 distance;
        Coordinates080F9B14 below;

        squared = dx * dx;
        squared += dz * dz;
        squared <<= 8;
        distance = (u16)func_08141898(squared) >> 4;
        squared = distance * distance;
        squared += dy * dy;
        squared <<= 8;
        distance = (u16)func_08141898(squared) >> 4;
        state->duration = func_08141870(distance, 5);
        if (state->duration < data_0839C7F6[2])
            state->duration = data_0839C7F6[2];
        state->motion = func_080D6238(&state->sprite, &state->from,
            &state->to, 0x50, state->duration, state->path_x,
            state->path_y, state->path_z, 0, task);
        below.x = state->to.x;
        below.y = state->to.y + 0xD0;
        below.z = state->to.z;
        state->drop = func_080D6284(&state->sprite, &state->to, &below,
            0x14, 0, state->curve, 0, 1, task);
        descriptor->phase++;
        break;
    }
    case 0x102: {
        u8 i;

        if (!func_080D63C8(state->motion))
            break;
        if (!func_080D63C8(state->drop))
            break;
        if (!func_080DE1F0(state->unit))
            break;
        for (i = 0; i < 3; i++) {
            func_080D659C(state->motion, &state->parts[i], data_0839C7F6[i]);
            func_080D659C(state->drop, &state->parts[i], data_0839C7F0[i]);
        }
        func_080D5C20(state->drop);
        func_0801115C(state->sprite, 1);
        func_080DBEB4(state->unit, 0);
        state->sound = func_080DFD8C(data_0839C7D0, 1, 4, 0, task);
        descriptor->phase++;
        break;
    }
    case 0x103: {
        /* The ROM copies this table (0x08149D6C) first in the phase (0x080F9E9C),
         * before the test that can leave it (0x080F9EBA). */
        s8 facing[4] = {0, 3, 0, 3};
        /* Tile deltas.  The ROM forms both before it narrows either to the s8
         * arguments of the call (0x080F9ECA-0x080F9EF0). */
        s8 dx, dz;
        u8 direction;
        Coordinates080F9B14 above;

        state->drop = func_080D6530(state->drop);
        if (state->drop)
            break;
        dx = (state->from.x - state->to.x) >> 5;
        dz = (state->from.z - state->to.z) >> 5;
        direction = func_0809D6BC(dx, dz);
        func_080DBC90(state->unit, facing[direction]);
        state->effect = func_080DDF68(state->object, 0, 0xA4, 1,
            &state->ready, data_0839C7C8, 0, 0, task);
        func_080D8CD4(state->object);
        above.x = state->from.x;
        above.y = state->from.y + 0xD0;
        above.z = state->from.z;
        state->drop = func_080D6284(&state->sprite, &above, &state->from,
            0xC, 0, state->curve, 0, 1, task);
        func_080107D4(state->sprite, above.x, above.y, above.z);
        func_0801115C(state->sprite, 0);
        state->timer = 30;
        descriptor->phase++;
        break;
    }
    case 0x104: {
        u16 x, y, z;
        u8 i;

        if (state->timer) {
            if (--state->timer)
                break;
        }
        if (func_080D8B4C())
            break;
        if (!func_080D63C8(state->drop))
            break;
        if (!state->ready)
            break;
        func_080DC414(state->unit, state->sprite, 0xFF);
        for (i = 0; i < 3; i++) {
            func_080DC414(state->unit, state->parts[i], 0xFF);
            func_080D659C(state->drop, &state->parts[i], data_0839C7FC[i]);
        }
        func_080D5C20(state->drop);
        func_0801115C(state->sprite, 1);
        func_08011040(state->sprite, &x, &y, &z);
        if (!state->flag) {
            state->halves[0] = func_080D5E80(data_085011A8, 0, x, y + 0x10,
                                             z, 0x3F1, 6);
            state->halves[1] = func_080D5E80(data_085011A8, 1, x, y + 0x10,
                                             z, 0x3F1, 7);
        } else {
            u8 index = func_080DD488(state->object) != 0x2D;

            func_080D45D0(data_088EB5B0, 9, 1, index, 1);
            state->halves[0] = func_080D5E80(data_08507424, index, x,
                                             y + 0x10, z, 0x37D, 9);
            state->halves[1] = func_080D5E80(data_08507424, 2, x, y + 0x10,
                                             z, 0x37D, 9);
        }
        func_08010884(state->halves[0], 1);
        func_08010884(state->halves[1], 1);
        if (func_08011128(state->sprite)) {
            func_08011118(state->halves[0], 1);
            func_08011118(state->halves[1], 1);
        }
        if (func_08011130(state->sprite)) {
            func_08011120(state->halves[0], 1);
            func_08011120(state->halves[1], 1);
        }
        func_08011058(state->halves[0], -1);
        func_08011058(state->halves[1], -2);
        descriptor->phase++;
        break;
    }
    case 0x105: {
        u16 x, y, z;

        func_08011040(state->sprite, &x, &y, &z);
        if (!*state->finished) {
            if (func_080D6478(state->drop))
                *state->finished = 1;
        }
        func_080107D4(state->halves[0], x, y + 0x10, z);
        func_080107D4(state->halves[1], x, y + 0x10, z);
        state->drop = func_080D6530(state->drop);
        if (state->drop)
            break;
        func_08011428(state->halves[0]);
        func_08011428(state->halves[1]);
        state->halves[0] = 0;
        state->halves[1] = 0;
        func_080DE3BC(state->unit, 0);
        func_080DBA50(state->effect);
        state->effect = func_080DE4F4(state->unit, 1, &state->ready,
            data_0839C7CC, 0, 0, task);
        descriptor->phase++;
        break;
    }
    case 0x106: {
        u8 i;

        if (!state->ready)
            break;
        func_080DC414(state->unit, state->sprite, 0xFF);
        for (i = 0; i < 3; i++)
            func_080DC414(state->unit, state->parts[i], 0xFF);
        func_080D5C20(state->motion);
        func_0801115C(state->sprite, 1);
        descriptor->phase++;
        break;
    }
    case 0x107:
        if (func_080D6478(state->motion))
            func_080DBEB4(state->unit, 1);
        state->motion = func_080D6530(state->motion);
        if (state->motion)
            break;
        func_08011428(state->sprite);
        state->sprite = 0;
        func_080D5F74(state->parts, 3);
        func_080DE3BC(state->unit, 0);
        func_080DBA50(state->effect);
        descriptor->phase++;
        break;
    case 0x108:
        if (!func_080DE1F0(state->unit))
            break;
        func_080DE33C(state->unit, state->direction, 1);
        descriptor->phase = 2;
        break;
    }
    return 0;
}
