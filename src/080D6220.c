#include "ffta.h"

typedef struct {
    u8 unknown_00[0x10];
    s32 value;
} TaskState;

extern TaskState *func_08005BFC(void *task);

/* Complete [0x080D6220, 0x080D6236): 22 bytes, 10 instructions. */
void func_080D6220(void *task, s16 value)
{
    func_08005BFC(task)->value = value;
}
