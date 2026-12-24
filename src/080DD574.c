#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0C];
    u16 flags;
} State080DD574;

/* Complete [0x080DD574, 0x080DD57E): 10 bytes, 5 instructions. */
u8 func_080DD574(const State080DD574 *object)
{
    return (object->flags >> 7) & 1;
}
