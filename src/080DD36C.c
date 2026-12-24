#include "ffta.h"

extern void **func_080DD47C(void *object);
extern u8 func_080C8240(void *unit);

/* Complete [0x080DD36C, 0x080DD380): 20 bytes, 8 instructions. */
u8 func_080DD36C(void *object)
{
    return func_080C8240(*func_080DD47C(object));
}
