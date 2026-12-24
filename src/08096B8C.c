#include "ffta.h"

typedef struct {
    void *context;
    u8 unknown_04[0x40];
    void *child;
} State08096B8C;

extern void func_0809D458(void *child);

/* Complete [0x08096B8C, 0x08096B9E): 18 bytes, 8 instructions. */
void *func_08096B8C(State08096B8C *state)
{
    func_0809D458(state->child);
    return state->context;
}
