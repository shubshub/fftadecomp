#include "ffta.h"

typedef struct {
    u8 unknown_00[0x0A];
    u16 value;
    u8 unknown_0C[0x10];
} Record0804C7B4;

/* Complete [0x0804C7B4, 0x0804C7C8): 20 bytes, 10 instructions. */
void func_0804C7B4(Record0804C7B4 *records, u16 index, u8 value)
{
    records[index].value = value;
}
