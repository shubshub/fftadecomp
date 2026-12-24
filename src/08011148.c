#include "ffta.h"

typedef struct {
    u8 unknown_00[0x2B];
    u8 field_2b;
} Struct08011148;

/* Complete [0x08011148, 0x0801114E): 6 bytes, 3 instructions. */
u8 func_08011148(const Struct08011148 *object)
{
    return object->field_2b;
}
