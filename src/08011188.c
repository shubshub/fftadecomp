#include "ffta.h"

struct State08011188 {
    u8 unknown_00[0x14];
    u16 flags;
};

/* Complete [0x08011188, 0x08011196): 14 bytes, 7 instructions. */
void func_08011188(struct State08011188 *state)
{
    state->flags |= 0x200;
}
