#include "ffta.h"
#include "control_flags.h"

// Complete target [0x0809E8F8, 0x0809EA5E): 358 bytes, 179 instructions.

typedef void (*ChildCallback)(void *child, u8 value, u32 a2, u32 a3,
                              u32 a4, u32 a5);
extern ChildCallback const data_08394034[];

typedef struct {
    u8 unknown_00[0x1F];
    s8 layer;
    u8 unknown_20[0x10];
    u32 flags;
    u8 unknown_34[0x20];
    void *child;
} Object0809E8F8;

typedef struct {
    Object0809E8F8 *object;
    u16 phase;
} Fade0809E8F8;

extern void func_0809801C(Object0809E8F8 *object);
extern void func_0809836C(Object0809E8F8 *object, u16 action, s8 layer, u16 mode);
extern void func_08141520(u16 sound);

u32 func_0809E8F8(Fade0809E8F8 *fade)
{
    switch (fade->phase) {
    case 0:
        g_control_flags_03000940.bldcnt_lo = 0x40;
        g_control_flags_03000940.bldcnt_hi = 0x3F;
        g_control_flags_03000940.bldalpha_lo = 0x10;
        g_control_flags_03000940.bldalpha_hi = 0;
        data_08394034[0](fade->object->child, 1, 0, 0, 0, 0);
        fade->phase = 1;
        break;
    case 1:
        if (g_control_flags_03000940.bldalpha_hi <= 15)
            g_control_flags_03000940.bldalpha_hi++;
        else
            fade->phase = 2;
        break;
    case 2:
        if (g_control_flags_03000940.bldalpha_lo != 0) {
            g_control_flags_03000940.bldalpha_lo--;
        } else {
            fade->object->flags = (fade->object->flags & ~0x820) | 8;
            func_0809801C(fade->object);
            func_08141520(0x90);
            func_0809836C(fade->object, 0, fade->object->layer, 0);
            fade->phase = 3;
        }
        break;
    case 3:
        if (g_control_flags_03000940.bldalpha_lo <= 15)
            g_control_flags_03000940.bldalpha_lo++;
        else
            fade->phase = 4;
        break;
    case 4:
        if (g_control_flags_03000940.bldalpha_hi != 0) {
            g_control_flags_03000940.bldalpha_hi--;
        } else {
            g_control_flags_03000940.bldcnt_lo = 0;
            g_control_flags_03000940.bldcnt_hi = 0;
            g_control_flags_03000940.bldalpha_lo = 0x10;
            g_control_flags_03000940.bldalpha_hi = 0;
            data_08394034[0](fade->object->child, 0, 0, 0, 0, 0);
            fade->phase = 5;
        }
        break;
    case 5:
        return 0;
    }
    return 1;
}
