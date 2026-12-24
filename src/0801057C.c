#include "ffta.h"

typedef struct {
    u8 unknown_000[6];
    u16 flags;
    u8 unknown_008[0x284];
    u16 field_28C;
} RenderState;

extern RenderState *func_0800C614(void *object);

/* Complete [0x0801057C, 0x0801059C): 32 bytes, 13 instructions. */
void func_0801057C(void *object)
{
    RenderState *state = func_0800C614(object);

    state->field_28C = 0;
    state->flags &= 0x7FFF;
}
