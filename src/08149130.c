#include "ffta.h"

extern u8 *data_0300616C;

/* Complete [0x08149130, 0x0814913C): 12 bytes, 3 instructions.
 * 01 48 00 68 70 47 00 00 6C 61 00 03.
 * The record array that func_0814914C stores. */
u8 *func_08149130(void)
{
    return data_0300616C;
}
