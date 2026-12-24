#include "ffta.h"

typedef struct {
    void *resource;
    s16 x;
    s16 y;
    u8 unknown_08[0x10];
    u16 unknown_18;
} Object080BA888;

/* Complete [0x080BA888, 0x080BA8A2): 26 bytes, 13 instructions. */
void func_080BA888(Object080BA888 *object, s16 x, s16 y)
{
    object->x += x;
    object->y += y;
    object->unknown_18 = 0;
}
