#include "ffta.h"
#include "control_flags.h"

/* Complete target: [0x08125DE8, 0x08125FA8), 448 bytes:
 * f0b5474680b486b00e1c151c318880204000814250d0814204dc002919d001290ed0c3e0
 * 81277f00b94200d19ce0b94262db0248814200d1a8e0b7e003010000a868002800d1b1e0
 * fbf7a2fe0020a860ace070682860b08aa873144c281c6430211c50221ef0d6fa2188c022
 * 1201101c084320804a342178f3200840217820700b48a3f769fb0006002800d18ee00949
 * bf20800109180878c006800fe8730a78192040421040087080e000004009000352020000
 * 000000020b48fbf75ffea860aa7b0a4b0a49009101214942019102910021039106210491
 * 9021890005910521ebf640fc034860e094070000b00800039009000301010000ebf6befc
 * 0004002854d0154a90464046a3f726fb0006002815d0124cbf20800123180320e97b0140
 * c9001a781920404210400843187040460021a3f72bfb0a4aa41800202080281c10300849
 * 4a69a0239b000021daf6f4fd1e202873378029e0520200000000000274210000b0080003
 * 287b002804d0013828730006002819d1a868fbf709fe0020a860014811e0000003010000
 * 0b49281c643000880880281cae3000784a310a78087029680120887103203080002006b0
 * 08bc9846f0bc02bc0847000040090003 */

typedef struct {
    u8 unknown_00[6];
    u8 done;
} Owner08125DE8;

typedef struct {
    u16 phase;
    u8 unknown_02[2];
    Owner08125DE8 *owner;
    u8 unknown_08[0x0C];
    u16 selection;
} Task08125DE8;

typedef struct {
    u16 display;
    u8 unknown_02[0x48];
    u8 bldcnt_lo;
    u8 unknown_4B[5];
} SavedControl08125DE8;

/* The same state layout as the neighbouring 0x08125A5C: the window at +0x08,
 * the timer at +0x0C, the saved world mode at +0x0F and a whole copy of the
 * control block at +0x64 (phase 0 copies 0x50 bytes there with
 * func_081443FC at 0x08125E4C; phase 0x103 reads +0x64 and +0xAE back). */
typedef struct {
    Owner08125DE8 *owner;
    u8 unknown_04[4];
    void *window;
    u8 timer;
    u8 unknown_0D;
    u8 selection;
    u8 saved_2FC0;
    u8 request[0x54];
    SavedControl08125DE8 saved_control;
} State08125DE8;

typedef struct {
    u8 unknown_0000[0x2174];
    u16 unknown_2174;
    u8 unknown_2176[0x2FC0 - 0x2176];
    u16 unknown_2FC0_0 : 3;
    u16 unknown_2FC0_3 : 2;
} Global08125DE8;

typedef struct {
    u8 unknown_00[0x14];
    void *destination;
} Display08125DE8;

extern Global08125DE8 g_state_02000000;
extern Display08125DE8 data_030008B0;
extern u8 data_03000990[];

extern void *func_081443FC(void *, const void *, u32);
extern u8 func_080C9540(u16 flag);
extern void func_080C9574(u16 flag, u16 enabled);
extern void *func_08121B64(u32 size);
extern void func_08121B78(void *object);
extern void func_0801174C(void *window, u8 id, u8 selection, void *first,
                          void *second, s32 x, s32 y, u32 width, u32 height,
                          u32 tile);
extern u16 func_08011860(void);
extern void func_08000B20(void *entry, u16 first, u32 second, u16 count);

s32 func_08125DE8(void *context, Task08125DE8 *task, State08125DE8 *state)
{
    switch (task->phase) {
    case 1:
        if (state->window) {
            func_08121B78(state->window);
            state->window = 0;
        }
        break;
    case 0: {
        __typeof__(g_control_flags_03000940) *control;

        state->owner = task->owner;
        state->selection = task->selection;
        control = &g_control_flags_03000940;
        func_081443FC(&state->saved_control, control, 0x50);
        control->display |= 0xC00;
        control->bldcnt_lo &= ~0xC;
        if (func_080C9540(0x252)) {
            state->saved_2FC0 = g_state_02000000.unknown_2FC0_3;
            g_state_02000000.unknown_2FC0_3 = 0;
        }
        break;
    }
    case 0x100:
        state->window = func_08121B64(0x794);
        func_0801174C(state->window, 5, state->selection, &data_030008B0,
                      data_03000990, -1, -1, 0, 6, 0x240);
        task->phase = 0x101;
        break;
    case 0x101:
        if (func_08011860()) {
            if (func_080C9540(0x252)) {
                g_state_02000000.unknown_2FC0_3 = state->saved_2FC0;
                func_080C9574(0x252, 0);
                g_state_02000000.unknown_2174 = 0;
            }
            func_08000B20(state->request, 0, (u32)data_030008B0.destination,
                          0x280);
            state->timer = 30;
            task->phase = 0x102;
        }
        break;
    case 0x102:
        if (state->timer) {
            if (--state->timer)
                break;
        }
        func_08121B78(state->window);
        state->window = 0;
        task->phase = 0x103;
        break;
    case 0x103:
        g_control_flags_03000940.display = state->saved_control.display;
        g_control_flags_03000940.bldcnt_lo = state->saved_control.bldcnt_lo;
        state->owner->done = 1;
        task->phase = 3;
        break;
    }
    return 0;
}
