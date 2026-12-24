#include "ffta.h"

typedef struct {
    u8 unknown_00[7];
    u8 flags;
    u8 unknown_08[8];
    u16 *state;
} TaskRecord;

extern TaskRecord *func_08005BFC(void *task);
extern void func_08148518(u16 *state);
extern void func_0814852C(u16 *state);

/* Complete [0x080D4834, 0x080D4870): 60 bytes, 27 instructions. */
void func_080D4834(void *task, u8 enabled)
{
    TaskRecord *record = func_08005BFC(task);

    if (enabled) {
        record->flags |= 0x80;
        if (record->state != 0)
            func_08148518(record->state);
    } else {
        record->flags &= ~0x80;
        if (record->state != 0)
            func_0814852C(record->state);
    }
}
