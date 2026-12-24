#include "ffta.h"

extern u8 func_080C832C(const void *object);
extern u16 *func_0808B8E4(u32 window, u32 plane, s32 x, s32 y);

/* Complete [0x08080D74, 0x08080DB4): 64 bytes, 26 instructions. */
u32 func_08080D74(const void *object)
{
    u32 result;

    if (func_080C832C(object) == 0) {
        *func_0808B8E4(2, 1, 28, 5) = 0;
        result = 0;
    } else {
        *func_0808B8E4(2, 1, 28, 5) = 0xD154;
        result = 1;
    }
    return result;
}
