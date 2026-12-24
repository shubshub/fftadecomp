#include "ffta.h"

typedef struct {
    u8 unknown_00[0xA];
    u8 value;
} ByteState;

/* Complete [0x0813EF30, 0x0813EF34): 4 bytes, 2 instructions. */
u8 func_0813EF30(const ByteState *state)
{
    return state->value;
}
