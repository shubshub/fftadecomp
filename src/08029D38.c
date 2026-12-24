#include "ffta.h"

struct FlaggedRange;

typedef struct {
    u8 unknown_00[0x7C];
    struct FlaggedRange *range;
} State08029D38;

extern u32 func_08021C5C(const struct FlaggedRange *object);

/* Complete [0x08029D38, 0x08029D48): 16 bytes, 7 instructions. */
u8 func_08029D38(const State08029D38 *state)
{
    return func_08021C5C(state->range);
}
