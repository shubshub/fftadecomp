#include "ffta.h"

typedef struct {
    u32 unknown_00;
    u32 value;
} TaskState;

extern void *data_020159C0;
extern TaskState *func_08005BFC(void *task);

/* Complete [0x080D3918, 0x080D392C): 20 bytes, 7 instructions. */
u32 func_080D3918(void)
{
    return func_08005BFC(data_020159C0)->value;
}
