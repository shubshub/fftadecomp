#include "ffta.h"

typedef struct {
    void *object;
    u8 unknown_04[0x5C];
} Entry08099520;

typedef struct {
    void *unit;
} State08099520;

extern Entry08099520 *func_080970E8(void *owner, void *unit);
extern void func_080CE2F0(void *object, u8 enabled);

/* Complete [0x08099520, 0x08099542): 34 bytes, 15 instructions. */
void func_08099520(void *owner, State08099520 *state)
{
    Entry08099520 *entry;

    while ((entry = func_080970E8(owner, state->unit)) != 0)
        func_080CE2F0(entry->object, 0);
}
