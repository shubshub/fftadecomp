#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0C];
    u32 value;
} HandleState;

extern HandleState *func_08005BFC(u32 handle);

/* Complete [0x080D7AF8, 0x080D7B08): 16 bytes, 7 instructions. */
void func_080D7AF8(u32 handle, u32 value)
{
    func_08005BFC(handle)->value = value;
}
