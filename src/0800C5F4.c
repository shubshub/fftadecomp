#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0E];
    u16 front;
    u8 unknown_10[8];
    u8 *buffers[2];
} ScanlineTask0800C5F4;

/* Complete [0x0800C5F4, 0x0800C600): 12 bytes, 6 instructions. */
u8 *func_0800C5F4(const ScanlineTask0800C5F4 *task)
{
    return task->buffers[task->front];
}
