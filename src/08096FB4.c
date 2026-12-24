#include "ffta.h"

typedef struct {
    void *unit;
    u8 x;
    u8 y;
} State08096FB4;

extern State08096FB4 data_0200F6A0;

/* Complete [0x08096FB4, 0x08096FC0): 12 bytes, 3 instructions. */
void *func_08096FB4(void)
{
    return data_0200F6A0.unit;
}
