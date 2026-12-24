#include "ffta.h"

typedef struct {
    void *object;
    u8 unknown_04[0x5C];
} Entry08099470;

struct State08099494;

extern Entry08099470 *func_08099494(void *owner, struct State08099494 *state);
extern void func_080CE1B0(void *object, u8 enabled);

/* Complete [0x08099470, 0x08099492): 34 bytes, 15 instructions. */
void func_08099470(void *owner, struct State08099494 *state)
{
    Entry08099470 *entry;

    while ((entry = func_08099494(owner, state)) != 0)
        func_080CE1B0(entry->object, 0);
}
