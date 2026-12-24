#include "ffta.h"

typedef struct {
    u8 unknown_00[0x54];
    u32 unknown_54;
} State080DD354;

/* Complete [0x080DD354, 0x080DD358): 4 bytes, 2 instructions. */
u32 func_080DD354(const State080DD354 *state)
{
    return state->unknown_54;
}
