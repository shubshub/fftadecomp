#include "ffta.h"
#include "control_flags.h"

/* Complete [0x0804E030, 0x0804E05C): 44 bytes, 19 instructions. */
void func_0804E030(void)
{
    g_control_flags_03000940.bldcnt_lo = 0x48;
    g_control_flags_03000940.bldcnt_hi = 0x33;
    g_control_flags_03000940.bldalpha_lo = 14;
    g_control_flags_03000940.bldalpha_hi = 9;
}
