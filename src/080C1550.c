#include "ffta.h"

typedef struct {
    u8 unknown_0000[0x54AF];
    u8 flags;
} State080C1550;

extern State080C1550 data_020101F8;

/* Complete [0x080C1550, 0x080C156C): 28 bytes, 10 instructions. */
void func_080C1550(void)
{
    data_020101F8.flags |= 2;
    data_020101F8.flags &= ~4;
}
