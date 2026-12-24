#include "ffta.h"

typedef struct {
    u32 value;
} WordRecord080DC1B8;

extern u32 func_080DD47C(WordRecord080DC1B8 *record);
extern u8 func_080DB944(u32 selector, u32 value);

/* Complete [0x080DC1B8, 0x080DC1CE): 22 bytes, 9 instructions. */
u8 func_080DC1B8(WordRecord080DC1B8 *record)
{
    return func_080DB944(4, func_080DD47C(record));
}
