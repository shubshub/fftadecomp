#include "ffta.h"

typedef struct {
    void *first;
    void *second;
    u8 unknown_08[0x28];
    const u8 *command;
} CommandContext;

/* Complete [0x08131040, 0x08131046): 6 bytes, 3 instructions. */
u8 func_08131040(const CommandContext *context)
{
    return *context->command;
}
