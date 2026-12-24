#include "ffta.h"

typedef struct {
    u8 unknown_00[4];
    u8 flags;
} State;

extern State *func_08005BFC(void *object);

/* Complete [0x080D3F5C, 0x080D3F82): 38 bytes, 18 instructions. */
void func_080D3F5C(void *object, u8 enabled)
{
    State *state = func_08005BFC(object);

    if (enabled)
        state->flags |= 2;
    else
        state->flags &= ~2;
}
