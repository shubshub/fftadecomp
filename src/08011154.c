#include "ffta.h"

typedef struct {
    u8 unknown_00[0x2C];
    s16 field_2c;
} Struct08011154;

/* Complete [0x08011154, 0x0801115A): 6 bytes, 3 instructions. */
s16 func_08011154(const Struct08011154 *object)
{
    return object->field_2c;
}
