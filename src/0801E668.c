#include "ffta.h"

typedef struct {
    u8 unknown_00[4];
    u8 format;
} State0801E668;

extern State0801E668 g_state_02007F40;

/* Complete [0x0801E668, 0x0801E674): 12 bytes, 3 instructions. */
u8 func_0801E668(void)
{
    return g_state_02007F40.format;
}
