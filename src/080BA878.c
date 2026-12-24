#include "ffta.h"

struct Display;

extern u8 func_080B7FC8(struct Display *display);

/* Complete [0x080BA878, 0x080BA886): 14 bytes, 6 instructions. */
u8 func_080BA878(struct Display *display)
{
    return func_080B7FC8(display);
}
