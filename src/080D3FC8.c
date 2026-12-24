#include "ffta.h"
#include "control_flags.h"

typedef struct {
    u8 unknown_00[5];
    u8 mode;
    u8 bldcnt_lo;
    u8 bldcnt_hi;
} State;

extern State *func_08005BFC(void *object);

/* Complete [0x080D3FC8, 0x080D3FF8): 48 bytes, 20 instructions. */
void func_080D3FC8(void *object, u8 mode)
{
    State *state = func_08005BFC(object);

    state->mode = mode;
    g_control_flags_03000940.bldcnt_lo = state->bldcnt_lo | (mode << 6);
    g_control_flags_03000940.bldcnt_hi = state->bldcnt_hi;
}
