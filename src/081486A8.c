#include "ffta.h"

typedef struct {
    u16 unknown_00;
    u16 flags;
} FlaggedObject;

/* Complete [0x081486A8, 0x081486C8): 32 bytes, 14 instructions. */
void func_081486A8(FlaggedObject *object, s32 enabled)
{
    if (enabled)
        object->flags |= 4;
    else
        object->flags &= ~4;
}
