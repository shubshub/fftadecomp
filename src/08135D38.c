/* Complete target: [0x08135D38, 0x08135D6C), 52 bytes, 19 instructions.
 * 00b509480949401801780320084008490a1c4c321078072010704d3108780c20
 * 087001bc0047000000000002c22f000040090003
 */
#include "ffta.h"
#include "control_flags.h"

/* The two low bits of the byte at +0x2FC2 are the mode, as in
 * src/08135D6C.c.  func_08135CFC stores it just before it calls this
 * function. */
typedef struct {
    u8 unknown_0000[0x2FC2];
    u8 mode : 2;
} State08135D38;

extern State08135D38 g_state_02000000;

/* Sets the blend weights: BLDALPHA's EVA to 7 and EVB to 12. */
void func_08135D38(void)
{
    /* plausible: identical arms whose test the ROM keeps (maintainer ruling
     * on shubshub/fftadecomp-kit#201, 2026-11-25; src/0814862C.c is the same
     * case).  0x08135D40 loads the mode byte, movs r0, #3 at 0x08135D42 and
     * ands r0, r1 at 0x08135D44 mask it, and nothing reads the result.  The
     * frame the branch needed is still there too (push {lr} at 0x08135D38,
     * pop {r0}; bx r0 at 0x08135D5A), in a function that calls nothing.  The
     * ROM does not show what the mode was compared with. */
    if (g_state_02000000.mode) {
        g_control_flags_03000940.bldalpha_lo = 7;
        g_control_flags_03000940.bldalpha_hi = 12;
    } else {
        g_control_flags_03000940.bldalpha_lo = 7;
        g_control_flags_03000940.bldalpha_hi = 12;
    }
}
