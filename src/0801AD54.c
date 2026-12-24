#include "ffta.h"

typedef struct {
    u8 unknown_00[0x29];
    u8 unknown_29;
} State0801AD54;

extern State0801AD54 data_02007F10;

/* Complete [0x0801AD54, 0x0801AD60): 12 bytes, 4 instructions. */
void func_0801AD54(u8 value)
{
    data_02007F10.unknown_29 = value;
}
