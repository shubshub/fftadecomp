#include "ffta.h"

/* Both halfwords start at the fade's length in frames (func_08146E54). */
typedef struct {
    u16 remaining;
    u16 duration;
} FadeTimer;

typedef struct {
    u16 active;
    u16 flags;
    u16 unknown_04;
    u16 first_color;
    u16 last_color;
    u16 unknown_0A;
    FadeTimer timer;
} PaletteAnimation;

/* The per-colour fade record func_08146E54 fills: each channel's error
 * term starts at half the duration and its delta is target - current.
 * The error terms are compared signed here (0x081466EE). */
typedef struct {
    u16 color;
    s16 step[3];
    s8 delta[3];
    u8 unknown_0B;
} PaletteFade;

extern u16 data_03003860[];
extern PaletteFade data_03003E68[];

/* Target: complete [0x081465E8, 0x08146864), 636 bytes.
 * f0b557464e464546e0b484b081460c30029081788a464a46908901281cd1d488
 * 13899c420fd80a4b0a4a6000c11800198000801800880880601c0004040c4846
 * 00898442f1d90020494608800ae1000060380003683e00034a46d48813899c42
 * 00d9fbe0ec464846418810200840002806d00f202040611c0391002800d1e5e0
 * 630016481a1810881f26064061460e801188f820800008404009614648801188
 * f820c0010840800a62469080181980000b494018012290460121057a007a0006
 * 00161f1c00280dda40420006050eff23984670423043c10f07e0000060380003
 * 683e00031f2e00d10021601c039000291dd03b1c3a1992001a49521829060916
 * 5088401a50800004002810da6a46414608060516134e10884019108018198000
 * 801941885144418009040029f3db381980000c4a8018012398460121457a407a
 * 0006001600280fda40420006050eff208046624651880904091448420843c10f
 * 07e00000683e0003634658881f2800d1002100291dd03b1c3a19920019481218
 * 290609169088401a90800004002810da6a46414608060516124e508840195080
 * 18198000801981885144818009040029f3db381980000b4a8018012398460121
 * 857a807a0006001600280dda40420006050eff20804662460423d15e48420843
 * c10f07e0683e000362460423d05e1f2800d1002100291dd03b1c3a1992001d48
 * 121829060916d088401ad0800004002810da6a46414608060516164e90884019
 * 9080181980008019c1885144c18009040029f3db104bfa186046418849010088
 * 01436346988880020143118003990804040c4a461289944200d804e7029b1888
 * 0138188004b038bc9846a146aa46f0bc01bc0047683e000360380003
 */
void func_081465E8(PaletteAnimation *animation)
{
    FadeTimer *timer = &animation->timer;
    /* The ROM reads only the low byte of the length (ldrb at 0x081465FA). */
    u8 duration = timer->duration;
    u16 index;

    if (timer->remaining == 1) {
        for (index = animation->first_color; index <= animation->last_color; index++)
            data_03003860[index] = data_03003E68[index].color;
        animation->active = 0;
        return;
    }

    for (index = animation->first_color; index <= animation->last_color; index++) {
        s16 rgb[3];
        s8 amount;
        s8 direction;
        u32 moving;

        /* When flag 0x10 is set, leave colour 0 of each 16-colour palette alone. */
        if ((animation->flags & 0x10) && !(index & 0xF))
            continue;

        rgb[0] = data_03003860[index] & 0x1F;
        rgb[1] = (data_03003860[index] & 0x3E0) >> 5;
        rgb[2] = (data_03003860[index] & 0x7C00) >> 10;

        amount = data_03003E68[index].delta[0];
        direction = 1;
        moving = 1;
        if (amount < 0) {
            amount = -amount;
            direction = -1;
            if (rgb[0] == 0)
                moving = 0;
        } else if (rgb[0] == 31) {
            moving = 0;
        }
        if (moving) {
            data_03003E68[index].step[0] -= amount;
            while (data_03003E68[index].step[0] < 0) {
                rgb[0] += direction;
                data_03003E68[index].step[0] += duration;
            }
        }

        amount = data_03003E68[index].delta[1];
        direction = 1;
        moving = 1;
        if (amount < 0) {
            amount = -amount;
            direction = -1;
            if (rgb[1] == 0)
                moving = 0;
        } else if (rgb[1] == 31) {
            moving = 0;
        }
        if (moving) {
            data_03003E68[index].step[1] -= amount;
            while (data_03003E68[index].step[1] < 0) {
                rgb[1] += direction;
                data_03003E68[index].step[1] += duration;
            }
        }

        amount = data_03003E68[index].delta[2];
        direction = 1;
        moving = 1;
        if (amount < 0) {
            amount = -amount;
            direction = -1;
            if (rgb[2] == 0)
                moving = 0;
        } else if (rgb[2] == 31) {
            moving = 0;
        }
        if (moving) {
            data_03003E68[index].step[2] -= amount;
            while (data_03003E68[index].step[2] < 0) {
                rgb[2] += direction;
                data_03003E68[index].step[2] += duration;
            }
        }

        data_03003860[index] = rgb[0] | (rgb[1] << 5) | (rgb[2] << 10);
    }
    timer->remaining--;
}
