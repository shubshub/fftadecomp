#include "ffta.h"

typedef struct {
    u8 unknown_00[8];
    u32 value;
} TaskState;

extern void *data_020159C0;
extern TaskState *func_08005BFC(void *task);

/* Complete [0x080D392C, 0x080D3940): 20 bytes, 7 instructions. */
u32 func_080D392C(void)
{
    return func_08005BFC(data_020159C0)->value;
}
