#include "ffta.h"

typedef struct {
    u8 unknown_000[0x79A];
    u8 value;
} State0802B560;

/* Complete [0x0802B560, 0x0802B56C): 12 bytes, 4 instructions. */
u8 func_0802B560(const State0802B560 *state)
{
    return state->value;
}
