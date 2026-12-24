#include "ffta.h"

typedef struct {
    u8 unknown_0000[0x153E];
    s16 value;
} State080B426C;

/* Complete [0x080B426C, 0x080B4278): 12 bytes, 4 instructions. */
void func_080B426C(State080B426C *state, s16 value)
{
    state->value = value;
}
