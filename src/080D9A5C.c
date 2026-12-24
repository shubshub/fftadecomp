#include "ffta.h"

typedef struct {
    u8 first;
    u8 second;
    u8 third;
    u8 fourth;
    u8 fifth;
    u8 sixth;
    u8 unknown_6[2];
} ObjectEntry;

typedef struct {
    u8 unknown_0[4];
    void *object;
} ObjectState;

extern ObjectState *func_08005BFC(void *task);
extern void func_0800DB0C(void *object, signed short first, u8 second, u8 third,
                         u8 fourth, u8 fifth, u8 sixth);

/* Complete [0x080D9A5C, 0x080D9A86): 42 bytes, 19 instructions. */
void func_080D9A5C(void *task, const ObjectEntry *entry)
{
    ObjectState *state = func_08005BFC(task);

    func_0800DB0C(state->object, entry->first, entry->second, entry->third,
                  entry->fourth, entry->fifth, entry->sixth);
}
