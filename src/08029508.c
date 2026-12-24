#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0C];
    u16 identifier;
} State08029508;

extern State08029508 *data_0200F438;

/* Complete [0x08029508, 0x08029514): 12 bytes, 4 instructions. */
void func_08029508(u16 identifier)
{
    data_0200F438->identifier = identifier;
}
