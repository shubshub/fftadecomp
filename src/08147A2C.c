#include "ffta.h"

struct Interval;

typedef struct {
    void *allocator;
    struct Interval *head;
} IntervalList;

extern IntervalList data_03003C60;
extern void func_0800718C(void *object);

/* Complete [0x08147A2C, 0x08147A44): 24 bytes, 9 instructions. */
void func_08147A2C(void)
{
    func_0800718C(data_03003C60.allocator);
    data_03003C60.allocator = 0;
}
