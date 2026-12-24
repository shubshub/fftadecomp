#include "ffta.h"

typedef struct {
    u8 unknown_000[0x1E0];
    u16 flags;
} ListOwner08021AC4;

/* Complete [0x08021AC4, 0x08021ACE): 10 bytes, 5 instructions. */
void func_08021AC4(ListOwner08021AC4 *owner, u16 flags)
{
    owner->flags = flags;
}
