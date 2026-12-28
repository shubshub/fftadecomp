#include "ffta.h"

/* The structures are those of src/080A1600.c, which runs the state set up here,
 * and of src/080A0FF0.c. */
typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u16 unknown_06;
} Position080A10D4;

typedef struct {
    s16 from[3];
    s16 to[3];
    void *owner;
    u8 unknown_10[0x3C];
} Marker080A10D4;

typedef struct {
    u8 unknown_00[8];
    void *field_08;
} Object08099C30;

typedef struct {
    u8 unknown_00[8];
    s16 x;
    s16 y;
    s16 z;
    u8 unknown_0E[0x72];
    const Object08099C30 *unknown_80;
} Object080A10D4;

typedef struct {
    Marker080A10D4 marker;
    u8 motion[0x180];
    Object080A10D4 *object;
    Position080A10D4 target;
    u16 animation;
    s16 count;
    s16 index;
    s16 curve;
    s16 value;
    s16 mode;
    Position080A10D4 points[0x100];
    s32 offscreen;
    u32 argument_a;
    u32 argument_b;
    u16 phase;
    u8 unknown_9F2[0x46];
} State080A10D4;

typedef void (*BufferInitializer)(void *destination, u32 size);

extern BufferInitializer g_callbacks_0836D4B8[];
extern void *func_08099C30(const Object08099C30 *object);
extern void func_080A0FF0(Marker080A10D4 *marker);

/* Clears the marker, stores its two ends and its owner, and sets up its
 * graphics.  The ROM has read all seven values (0x080A1160-0x080A118C) before
 * it clears the marker (0x080A119A). */
static inline void start_marker(Marker080A10D4 *marker, s16 from_x, s16 from_y,
                                s16 from_z, s16 to_x, s16 to_y, s16 to_z,
                                void *owner)
{
    g_callbacks_0836D4B8[0](marker, sizeof(*marker));
    marker->from[0] = from_x;
    marker->from[1] = from_y;
    marker->from[2] = from_z;
    marker->to[0] = to_x;
    marker->to[1] = to_y;
    marker->to[2] = to_z;
    marker->owner = owner;
    func_080A0FF0(marker);
}

/* Complete [0x080A10D4, 0x080A11DC): 264 bytes, 120 instructions, including the
 * literal pool.
 *
 * Clears a state for func_080A1600, stores its parameters and starts its marker
 * between the object and the target. */
void func_080A10D4(State080A10D4 *state, Object080A10D4 *object,
                   const Position080A10D4 *target, u16 animation, s8 value, s32 mode,
                   s32 curve, s32 count,
                   u32 argument_a, u32 argument_b)
{
    g_callbacks_0836D4B8[0](state, sizeof(*state));
    state->argument_b = argument_b;
    state->curve = curve;
    state->count = count;
    state->value = value << 5;
    state->mode = mode;
    state->object = object;
    state->target = *target;
    state->animation = animation;
    state->argument_a = argument_a;
    start_marker(&state->marker, state->object->x, state->object->y,
                 state->object->z, state->target.x, state->target.y,
                 state->target.z, func_08099C30(state->object->unknown_80));
}
