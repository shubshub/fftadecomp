#include "ffta.h"

typedef struct {
    u8 unknown_00[0x58];
    u32 unknown_58;
} State080DD358;

/* Complete [0x080DD358, 0x080DD35C): 4 bytes, 2 instructions. */
u32 func_080DD358(const State080DD358 *state)
{
    return state->unknown_58;
}
