#include "ffta.h"

typedef struct {
    u8 status;
    u8 unknown_01[0x0D];
    u16 field_0e;
    u16 field_10;
} State08011004;

/* Complete [0x08011004, 0x08011010): 12 bytes, 6 instructions. */
void func_08011004(State08011004 *state)
{
    state->field_0e = 0;
    state->field_10 = 0;
    state->status = 1;
}
