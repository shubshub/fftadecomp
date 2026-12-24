#include "ffta.h"

typedef struct {
    void *unit;
    u8 x;
    u8 y;
} State08096FCC;

extern State08096FCC data_0200F6A0;

/* Complete [0x08096FCC, 0x08096FD8): 12 bytes, 4 instructions. */
void func_08096FCC(u8 x, u8 y)
{
    data_0200F6A0.x = x;
    data_0200F6A0.y = y;
}
