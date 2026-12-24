#include "ffta.h"

typedef struct {
    u8 unknown_00[6];
    u16 flags;
} RenderState;

extern RenderState *func_0800C614(void *object);

/* Complete [0x080100E0, 0x0801010C): 44 bytes, 18 instructions. */
void func_080100E0(void *object, u8 enabled)
{
    RenderState *state = func_0800C614(object);

    if (enabled)
        state->flags |= 2;
    else
        state->flags &= 0xFFFD;
}
