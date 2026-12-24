#include "ffta.h"

typedef struct {
    u8 unknown_000[0x9BA];
    u8 availability[24];
} GridState;

extern GridState *data_03002818;

/* Complete [0x0808A098, 0x0808A0B4): 28 bytes, 9 instructions. */
u8 func_0808A098(s32 column, s32 row)
{
    return data_03002818->availability[column + row * 4];
}
