#include "ffta.h"

typedef struct {
    u32 flags;
    u32 unknown_04;
} FlaggedValue;

/* Complete [0x08021DDC, 0x08021DE0): 4 bytes, 2 instructions. */
u32 func_08021DDC(const FlaggedValue *object)
{
    return object->unknown_04;
}
