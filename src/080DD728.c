#include "ffta.h"

struct State080DD728 {
    u8 unknown_00[0x30];
    u32 flags;
};

/* Complete [0x080DD728, 0x080DD730): 8 bytes, 4 instructions. */
void func_080DD728(struct State080DD728 *state, u32 mask)
{
    state->flags &= ~mask;
}
