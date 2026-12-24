#include "ffta.h"

typedef struct {
    u8 unknown_00[6];
    u16 flags;
} ObjectState;

extern ObjectState *func_0800C614(void *object);

/* Complete [0x08010560, 0x0801057C): 28 bytes, 13 instructions. */
u8 func_08010560(void *object)
{
    if (func_0800C614(object)->flags & 0x8000)
        return 1;
    return 0;
}
