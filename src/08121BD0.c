#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0C];
    u8 mode;
} CommandManager;

extern CommandManager *data_020159CC;

/* Complete [0x08121BD0, 0x08121BDC): 12 bytes, 4 instructions. */
u8 func_08121BD0(void)
{
    return data_020159CC->mode;
}
