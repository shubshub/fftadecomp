#include "ffta.h"

/* Complete [0x080A0BB8, 0x080A0D02): 330 bytes, 165 instructions, with one
 * literal word at 0x080A0C54.
 * f0b557464e464546e0b499b0071c2198229c239d249eb446259eb0460904090c89461204
 * 120c92461b041b0c16930004060c2404240c2d042d0c60460004010c179142461204120c
 * 90461448c02149000268381ca1f01efb2698002820d14a46110409145046020412141698
 * 03041b14300400140090200400140190280400140290179c200400140390279e04962698
 * 0590381cfff702fe2ee00000b8d4360831040914220412142b041b144c46200400140090
 * 5646300400140190169c200400140290179e3004001403902798049001200590381cfff7
 * e1fd2822b95e388e388539862a24395f788e788579862c26b95fb88eb885b98640460104
 * 0914381cfff780fe0024381c48300022815e051c8c4212da5820211c4143783179180a1c
 * 18320b1c303306ae0096032067f7ccfb01340021685e8442ecdb19b038bc9846a146aa46
 * f0bc01bc0047
 */

typedef signed long long s64;
typedef void (*BufferInitializer)(void *destination, u32 size);

typedef struct {
    s64 times[3];
    s64 heights[3];
    s64 coefficients[3];
    u8 unknown_48[0x10];
} Curve;

typedef struct {
    u8 unknown_00[0x28];
    s16 start_x;
    s16 start_y;
    s16 start_z;
    u8 unknown_2E[2];
    s16 end_x;
    s16 end_y;
    s16 end_z;
    u8 unknown_36[0x12];
    s16 count;
    u8 unknown_4A[0x2E];
    Curve curves[3];
} Motion;

extern BufferInitializer const g_callbacks_0836D4B8[];
extern void func_080A0854(Motion *motion, s16 start_x, s16 start_y,
                          s16 start_z, s16 end_x, s16 end_y, s16 end_z,
                          s16 limit, s32 keep_end_height, s32 reversed);
extern void func_080A09BC(Motion *motion, s32 speed);
extern void func_08008480(s32 count, const s64 *knots, const s64 *values,
                          s64 *coefficients, s64 *workspace);

/* Prepare a motion between two positions.  A reversed motion is laid out from
 * its end to its start, then the two positions are swapped back. */
void func_080A0BB8(Motion *motion, s16 start_x, s16 start_y, s16 start_z,
                   s16 end_x, s16 end_y, s16 end_z, s16 limit, s16 speed,
                   s32 reversed, s32 keep_end_height)
{
    /* The solver uses 2 * count of these: 6 of the 8 the ROM allocates. */
    s64 workspace[8];
    s32 swap;
    s32 i;

    g_callbacks_0836D4B8[0](motion, sizeof(*motion));
    if (reversed == 0) {
        func_080A0854(motion, start_x, start_y, start_z, end_x, end_y, end_z,
                      limit, keep_end_height, reversed);
    } else {
        func_080A0854(motion, end_x, end_y, end_z, start_x, start_y, start_z,
                      limit, keep_end_height, 1);
        swap = motion->start_x;
        motion->start_x = motion->end_x;
        motion->end_x = swap;
        swap = motion->start_y;
        motion->start_y = motion->end_y;
        motion->end_y = swap;
        swap = motion->start_z;
        motion->start_z = motion->end_z;
        motion->end_z = swap;
    }
    func_080A09BC(motion, speed);
    for (i = 0; i < motion->count; i++)
        func_08008480(3, motion->curves[i].times, motion->curves[i].heights,
                      motion->curves[i].coefficients, workspace);
}
