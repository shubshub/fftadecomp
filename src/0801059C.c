#include "ffta.h"

typedef struct {
    u8 unknown_00[6];
    u16 flags;
} ObjectState;

extern ObjectState *func_0800C614(void *object);

/* Complete [0x0801059C, 0x080105B8): 28 bytes, 13 instructions. */
u8 func_0801059C(void *object)
{
    if (func_0800C614(object)->flags & 0x8000)
        return 1;
    return 0;
}
