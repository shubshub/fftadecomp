#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0E];
    u8 flags;
} ObjectState;

extern ObjectState *func_08005BFC(int index);

/* Complete [0x080D61BC, 0x080D61E2): 38 bytes, 18 instructions. */
void func_080D61BC(int index, u8 enabled)
{
    ObjectState *state = func_08005BFC(index);

    if (enabled)
        state->flags |= 4;
    else
        state->flags &= ~4;
}
