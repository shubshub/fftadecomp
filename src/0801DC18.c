#include "ffta.h"

typedef struct {
    u8 unknown_00[0x12];
    u16 selector;
} TransferState0801DC18;

extern TransferState0801DC18 data_02007F10;

/* Complete [0x0801DC18, 0x0801DC24): 12 bytes, 3 instructions. */
u16 func_0801DC18(void)
{
    return data_02007F10.selector;
}
