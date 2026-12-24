#include "ffta.h"

struct State080BDCAC {
    u8 unknown00[0x400];
    u8 flags[0x100];
};

/* Complete [0x080BDCAC, 0x080BDCCE): 34 bytes, 17 instructions. */
void func_080BDCAC(struct State080BDCAC *state, u8 column, u8 row, u8 direction)
{
    state->flags[column + row * 16] |= 1 << direction;
}
