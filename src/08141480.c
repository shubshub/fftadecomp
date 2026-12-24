#include "ffta.h"
#include "control_flags.h"

/* Complete [0x08141480, 0x081414BC): 60 bytes, 21 instructions. */
void func_08141480(s32 enabled)
{
    if (enabled) {
        g_control_flags_03000940.bg2cnt = 0x1200;
        g_control_flags_03000940.bg3cnt = 0x1001;
    } else {
        g_control_flags_03000940.bg2cnt = 0x1201;
        g_control_flags_03000940.bg3cnt = 0x1000;
    }
}
