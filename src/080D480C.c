#include "ffta.h"

typedef struct {
    u8 unknown_00[6];
    u8 value;
} TaskRecord;

extern TaskRecord *func_08005BFC(void *task);

/* Complete [0x080D480C, 0x080D481E): 18 bytes, 8 instructions. */
void func_080D480C(void *task, u16 value)
{
    func_08005BFC(task)->value = value;
}
