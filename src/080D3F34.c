#include "ffta.h"

typedef struct {
    u8 unknown_00[4];
    u8 flags;
} State;

extern State *func_08005BFC(void *object);

/* Complete [0x080D3F34, 0x080D3F5A): 38 bytes, 18 instructions. */
void func_080D3F34(void *object, u8 enabled)
{
    State *state = func_08005BFC(object);

    if (enabled)
        state->flags |= 1;
    else
        state->flags &= ~1;
}
