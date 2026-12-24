#include "ffta.h"

typedef struct {
    u8 unknown_00[0x798];
    u8 value;
} ValueState;

/* Complete [0x0802B578, 0x0802B582): 10 bytes, 5 instructions. */
u8 func_0802B578(const ValueState *state)
{
    return state->value;
}
