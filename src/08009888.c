/* Complete target: [0x08009888, 0x080098C4), 60 bytes, 20 instructions and
 * five literal words.
 * 10b509490022012048710a71074808494318084c01190a700749401800210280
 * 197010bc01bc0047d00e000300000002be2f0000bf2f0000bc2f0000
 */
#include "ffta.h"

/* The play time clock, with the names of src/0813BBB8.c, which counts it. */
struct Timer08009888 {
    u8 unknown_00[4];
    u8 frames;
    u8 enabled;
};

struct State08009888 {
    u8 unknown_0000[0x2FBC];
    u16 hours;
    u8 minutes;
    u8 seconds;
};

extern struct Timer08009888 data_03000ED0;
extern struct State08009888 g_state_02000000;

/* Starts the clock at 0:00:00. */
void func_08009888(void)
{
    data_03000ED0.enabled = 1;
    data_03000ED0.frames = 0;
    /* The minutes are cleared twice.  The first store is not in the ROM, but
     * the address it needs is: formed at 0x08009898, before those of the
     * seconds and the hours, and kept in r3 for the last store (0x080098A8). */
    g_state_02000000.minutes = 0;
    g_state_02000000.seconds = 0;
    g_state_02000000.hours = 0;
    g_state_02000000.minutes = 0;
}
