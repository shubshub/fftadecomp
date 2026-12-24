#include "ffta.h"

typedef struct {
    u8 unknown_00[0x14];
    u16 field_14;
} Struct08011180;

/* Complete [0x08011180, 0x08011188): 8 bytes, 4 instructions. */
u8 func_08011180(const Struct08011180 *item)
{
    return !(item->field_14 & 1);
}
