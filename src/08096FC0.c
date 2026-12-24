#include "ffta.h"

typedef struct {
    void *unit;
    u8 x;
    u8 y;
} State08096FC0;

extern State08096FC0 data_0200F6A0;

/* Complete [0x08096FC0, 0x08096FCC): 12 bytes, 3 instructions. */
void func_08096FC0(void *unit)
{
    data_0200F6A0.unit = unit;
}
