#include "ffta.h"

extern u8 func_080C8240(void *unit);

/* Complete [0x080DD35C, 0x080DD36C): 16 bytes, 7 instructions. */
u8 func_080DD35C(void **object)
{
    return func_080C8240(*object);
}
