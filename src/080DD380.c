#include "ffta.h"

extern void *func_0800A654(u32 size);
extern void func_0800A668(void *pointer);
extern void *func_08096D7C(void);
extern u32 func_08099CDC(void *context, void **list);

/* Complete [0x080DD380, 0x080DD3C2): 66 bytes, 29 instructions. */
u8 func_080DD380(void **destination)
{
    void **list = func_0800A654(0x60);
    u8 count = func_08099CDC(func_08096D7C(), list);
    u8 index;

    for (index = 0; index < count; index++)
        destination[index] = list[index];
    func_0800A668(list);
    return count;
}
