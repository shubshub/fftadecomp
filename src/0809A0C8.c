#include "ffta.h"

typedef struct {
    u8 unknown00[0x24];
    u32 flags;
} FlagObject;

/* Complete [0x0809A0C8, 0x0809A0D2): 10 bytes, 5 instructions. */
u8 func_0809A0C8(const FlagObject *object)
{
    return !(object->flags & 2);
}
