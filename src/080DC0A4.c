#include "ffta.h"

struct Group;

typedef struct {
    u8 unknown_00[8];
    s16 x;
    s16 y;
    s16 z;
} PositionState;

extern u32 func_080DD4B4(struct Group *group, u8 index);
extern u8 func_080DB8AC(const PositionState *state);

/* Complete [0x080DC0A4, 0x080DC0BA): 22 bytes, 9 instructions. */
u8 func_080DC0A4(struct Group *group, u8 index)
{
    return func_080DB8AC((const PositionState *)func_080DD4B4(group, index));
}
