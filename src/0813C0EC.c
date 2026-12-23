#include "ffta.h"
#include "control_flags.h"

/* Complete target [0x0813C0EC, 0x0813D4A0): 5044 bytes, including the
 * literal pools.  The ending scene task that func_0813BF5C (src/0813BF5C.c)
 * installs in the runner data_0200F3A0.  A state machine on *state: case 0
 * allocates and sets up the scene object data_0200F3B0, case 1 plays the
 * opening part, case 2 resets the event tables, case 3 plays the cues of
 * data_083A9240, and cases 4 and 0xFF tear the scene down.  Every frame then
 * steps the three layers and the two windows, advances the frame count and
 * lets START skip the scene. */

typedef struct PaletteTransition PaletteTransition;

typedef struct {
    u8 unknown_00[8];
} Blend0813C0EC;

typedef struct {
    u8 unknown_00[0x24];
} Window0813C0EC;

typedef struct {
    u8 unknown_0000[0x11BC];
} Layer0813C0EC;

typedef struct {
    u8 unknown_00[0x4C];
} PaletteFade0813C0EC;

typedef struct {
    u8 unknown_0000[0x8004];
    u8 animations[20][0x90];        /* as src/0813D4A0.c */
    u16 animation_ids[20];
    u8 animation_active[20];
    u16 skip_timer;
    u8 unknown_8B82[2];
    Blend0813C0EC blend;
    Window0813C0EC windows[2];
    u8 unknown_8BD4[4];
    u16 colors[0x200];
    u32 frame;                      /* 0x8FD8 */
    u32 timers[100];
    u8 states[100];
    u8 events[100];
    u8 skipping;                    /* 0x9234 */
    u8 unknown_9235[3];
    PaletteTransition *transition;
    u8 unknown_923C[0x284];
    Layer0813C0EC layers[3];        /* 0x94C0 */
    PaletteFade0813C0EC fades[5];   /* 0xC9F4 */
} Scene0813C0EC;

/* The palette fade cues of case 1. */
typedef struct {
    u32 start;
    u32 end;
    const u16 *first;
    const u16 *second;
    u8 palette;
    u8 direction;
    u16 duration;
} FadeCue0813C0EC;

typedef struct {
    u16 held;
    u16 pressed;
    u16 repeated;
} Input0813C0EC;

typedef struct {
    u8 unknown_00[0x14];
    u16 *destination;
} Display0813C0EC;

typedef void (*BufferInitializer0813C0EC)(void *destination, u32 size);

extern Scene0813C0EC *data_0200F3B0;
extern Table data_0200F3A0;
extern u8 g_state_0200F390;
extern u8 data_0300280C;
extern Input0813C0EC data_03000000;
extern u16 data_03003860[];
extern Display0813C0EC data_03000E60;
extern Display0813C0EC data_03000E80;
extern BufferInitializer0813C0EC g_callbacks_0836D4B8[];
extern const u8 data_083A8EAC[];
extern const FadeCue0813C0EC data_083A8EFC[];
extern const u16 data_083A8FE0[];
extern const u16 data_083A8FE8[];
extern const u16 data_083A8FF0[];
extern const u16 data_083A8FF8[];
extern const u16 data_083A9000[];
extern const u16 data_083A9008[];
extern const u16 data_083A9010[];
extern const u16 data_083A9018[];
extern const u16 data_083A9020[];
extern const u16 data_083A9028[];
extern const u16 data_083A9030[];
extern const u16 data_083A9038[];
extern const u16 data_083A9040[];
extern const u16 data_083A9048[];
extern const u16 data_083A9050[];
extern const u8 data_083A9218[];
extern const u32 data_083A9240[];

extern void func_08000D90(u32 channel);
extern void func_08002824(u32 value);
extern void func_08006B9C(Table *runner);
extern u8 func_080C9540(u16 flag);
extern void *func_0813C0C4(u32 bytes);
extern void func_0813C0D8(void *object);
extern void func_0813D4A0(u8 index);
extern void func_0813D518(void);
/* The callee never reads its second argument.  The ROM passes the address of
 * states[1] (adds r1, r3, r4 at 0x0813C4C0). */
extern s32 func_0813D6A0(u8 *state, u8 *unused, u32 *elapsed, u32 *timer);
extern void func_0813DAFC(PaletteTransition *transition);
extern void func_0813DB44(Window0813C0EC *window);
/* The coordinates are signed: -80 reaches the callee as a full word
 * (movs r3, #0x50; rsbs r3, r3, #0 at 0x0813C53A). */
extern s32 func_0813DD58(u8 layer, u16 duration, u16 elapsed, s16 first_x,
                         s16 first_y, s16 last_x, s16 last_y);
extern void func_0813E1DC(Layer0813C0EC *layer, u16 x, u16 y, u16 amount,
                          u16 count);
extern void func_0813E348(Layer0813C0EC *layer, u16 x, u16 y, u16 amount);
extern void func_0813E9F4(PaletteFade0813C0EC *fade, u8 palette,
                          const u16 *first, const u16 *second, u16 duration,
                          u8 direction);
extern void func_0813EAD4(PaletteFade0813C0EC *fade);
extern void func_0813EB64(Blend0813C0EC *blend);
/* The callee takes three arguments.  Every call here also sets a fourth, 0
 * (movs r3, #0, first at 0x0813C1BC). */
extern void func_0813EBC0(Window0813C0EC *window, const u16 *source, u8 kind,
                          u8 unknown);
extern void func_0813EC04(Window0813C0EC *window, const u16 *source,
                          u32 duration);
extern void func_0813EC28(Window0813C0EC *window, const u16 *source,
                          u32 value);
extern void func_0813EC5C(Window0813C0EC *window, u8 value);
extern void func_0813EC64(Window0813C0EC *window, u16 *values);
extern void func_0813EE18(u8 *animation, u8 mode);
/* mode is signed: -1 reaches the callee as a full word (subs r2, #3 at
 * 0x0813C5AC). */
extern void func_0813EE20(Layer0813C0EC *layer, const u16 *position,
                          u8 record_mode, u16 value, u8 count, u8 setting_c,
                          u8 setting_d, u8 setting_b, u8 setting_e, s8 mode,
                          u16 first, u16 second);
/* The callee stores script as a plain word.  Here it is a table's address. */
extern void func_0813EEF8(Layer0813C0EC *layer, const u8 *script);
extern void func_0813EF2C(Layer0813C0EC *layer, u8 value);
extern void func_0813EF34(Layer0813C0EC *layer, u8 value);
extern void func_0813EF38(Layer0813C0EC *layer, const u16 *position);
extern void func_0813F124(PaletteFade0813C0EC *fade);
extern void func_0813F12C(PaletteFade0813C0EC *fade);
extern void func_0813F134(Blend0813C0EC *blend);
extern void func_0813F13C(Blend0813C0EC *blend, u8 value);
extern void func_0813F140(Blend0813C0EC *blend, u8 first, u8 last, u16 mode,
                          u16 duration);
extern void func_0813F22C(void);
extern void func_0813F438(void);
extern void func_0813F604(void);
extern void func_0813F794(void);
extern void func_0813F898(void);
extern void func_0813F934(void);
extern void func_0813F9F8(void);
extern void func_0813FAA0(void);
extern void func_0813FC24(void);
extern void func_0813FC8C(void);
extern void func_0813FCF0(void);
extern u16 func_0814180C(void);
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_081416DC(u16 value);
extern void func_081457FC(void);
extern PaletteTransition *func_08147A7C(u16 start, u16 count, u16 duration);
extern PaletteTransition *func_08147AD0(u16 start, u16 count, u16 duration);
extern PaletteTransition *func_08147D2C(u16 start, u16 count, u16 duration,
                                        const u16 *source);
extern void func_08148540(void);
extern void func_08148600(PaletteTransition *transition);

void func_0813C0EC(u8 index, u8 *state)
{
    u8 i;

    switch (*state) {
    case 0:
        func_08002824(0x31A);
        data_0200F3B0 = func_0813C0C4(sizeof(Scene0813C0EC));
        g_callbacks_0836D4B8[0](data_0200F3B0, sizeof(Scene0813C0EC));
        g_callbacks_0836D4B8[0](data_0200F3B0->timers,
                                sizeof(data_0200F3B0->timers));
        g_callbacks_0836D4B8[0](data_0200F3B0->states,
                                sizeof(data_0200F3B0->states));
        g_callbacks_0836D4B8[0](data_0200F3B0->events,
                                sizeof(data_0200F3B0->events));
        func_0813F134(&data_0200F3B0->blend);
        func_081457FC();
        func_0813F22C();
        func_0813F604();
        func_0813EF34(&data_0200F3B0->layers[0], 0);
        func_0813EF34(&data_0200F3B0->layers[1], 0);
        func_0813EF34(&data_0200F3B0->layers[2], 0);
        func_0813EBC0(&data_0200F3B0->windows[0], data_083A9008, 0, 0);
        func_0813EBC0(&data_0200F3B0->windows[1], data_083A9008, 1, 0);
        func_0813EC28(&data_0200F3B0->windows[0], 0, 0);
        g_control_flags_03000940.bg0hofs = -80;
        g_control_flags_03000940.bg0vofs = -8;
        data_0200F3B0->frame = 0;
        *state = 1;
        for (i = 0; i < 5; i++)
            func_0813F124(&data_0200F3B0->fades[i]);
        break;

    case 1:
        if (data_0200F3B0->frame == 60 && !data_0200F3B0->skipping
            && !func_080C9540(0x44))
            data_0200F3B0->events[0] = 1;
        if (data_0200F3B0->frame == 1 && !data_0200F3B0->skipping)
            data_0200F3B0->events[1] = 1;
        if (data_0200F3B0->frame == 1 && !data_0200F3B0->skipping)
            data_0200F3B0->events[2] = 1;
        if (data_0200F3B0->frame == 60 && !data_0200F3B0->skipping)
            data_0200F3B0->events[3] = 1;
        if (data_0200F3B0->frame == 240 && !data_0200F3B0->skipping)
            data_0200F3B0->events[4] = 1;
        if (data_0200F3B0->frame == 330 && !data_0200F3B0->skipping)
            data_0200F3B0->events[5] = 1;
        if (data_0200F3B0->frame == 334 && !data_0200F3B0->skipping)
            data_0200F3B0->events[6] = 1;
        if (data_0200F3B0->frame == 335 && !data_0200F3B0->skipping)
            data_0200F3B0->events[7] = 1;
        if (data_0200F3B0->frame == 510 && !data_0200F3B0->skipping)
            data_0200F3B0->events[8] = 1;
        if (data_0200F3B0->frame == 660 && !data_0200F3B0->skipping)
            data_0200F3B0->events[9] = 1;
        if (data_0200F3B0->frame == 720 && !data_0200F3B0->skipping)
            data_0200F3B0->events[10] = 1;

        if (!data_0200F3B0->skipping) {
            for (i = 0; i < 5; i++) {
                if (data_083A8EFC[i].start == data_0200F3B0->frame)
                    func_0813E9F4(&data_0200F3B0->fades[i],
                                  data_083A8EFC[i].palette,
                                  data_083A8EFC[i].first,
                                  data_083A8EFC[i].second,
                                  data_083A8EFC[i].duration,
                                  data_083A8EFC[i].direction);
                else if (data_083A8EFC[i].end == data_0200F3B0->frame)
                    func_0813F12C(&data_0200F3B0->fades[i]);
                func_0813EAD4(&data_0200F3B0->fades[i]);
            }
        }

        if (data_0200F3B0->events[0])
            data_0200F3B0->events[0] = func_0813D6A0(
                &data_0200F3B0->states[0], &data_0200F3B0->states[1],
                &data_0200F3B0->timers[0], &data_0200F3B0->timers[1]);
        if (data_0200F3B0->events[1]) {
            func_0813DAFC(func_08147D2C(1, 239, 30,
                                        &data_0200F3B0->colors[1]));
            func_0813DAFC(func_08147D2C(255, 1, 30,
                                        &data_0200F3B0->colors[255]));
            func_0813DAFC(func_08147D2C(240, 15, 30,
                                        &data_0200F3B0->colors[240]));
            data_0200F3B0->events[1] = 0;
        }
        if (data_0200F3B0->events[2]) {
            data_0200F3B0->events[2] = func_0813DD58(
                0, 300, data_0200F3B0->timers[2], -80, -8, -80, 104);
            data_0200F3B0->timers[2]++;
        }
        if (data_0200F3B0->events[3]) {
            if (!func_080C9540(0x44))
                func_081416DC(42);
            data_0200F3B0->events[3] = 0;
            func_0813EF34(&data_0200F3B0->layers[0], 1);
            func_0813EE20(&data_0200F3B0->layers[0], data_083A8FE0, 0, 700,
                          25, 0, 0, 0, 2, -1, 0, 0);
            func_0813EEF8(&data_0200F3B0->layers[0], data_083A8EAC);
        }
        if (data_0200F3B0->events[4]) {
            func_0813DAFC(func_08147AD0(1, 239, 25));
            data_0200F3B0->events[4] = 0;
        }
        if (data_0200F3B0->events[5]) {
            func_0813FC24();
            data_0200F3B0->events[5] = 0;
        }
        if (data_0200F3B0->events[6]) {
            func_0813FC8C();
            func_0813DAFC(func_08147D2C(1, 239, 25,
                                        &data_0200F3B0->colors[1]));
            func_0813EE20(&data_0200F3B0->layers[1], data_083A8FE8, 6, 700,
                          25, 4, 1, 2, 2, -1, 0, 0);
            func_0813EF34(&data_0200F3B0->layers[1], 1);
            data_0200F3B0->events[6] = 0;
        }
        if (data_0200F3B0->events[7]) {
            data_0200F3B0->events[7] = func_0813DD58(
                0, 240, data_0200F3B0->timers[3], -72, -8, -72, 104);
            data_0200F3B0->timers[3]++;
        }
        if (data_0200F3B0->events[8]) {
            func_0813EC04(&data_0200F3B0->windows[0], data_083A9010, 50);
            data_0200F3B0->events[8] = 0;
        }
        if (data_0200F3B0->events[9]) {
            for (i = 0; i < 5; i++)
                func_0813F12C(&data_0200F3B0->fades[i]);
            func_08148540();
            func_0813DAFC(func_08147A7C(368, 80, 10));
            func_0813DAFC(func_08147A7C(1, 239, 10));
            func_0813DAFC(func_08147A7C(352, 16, 10));
            data_0200F3B0->events[9] = 0;
        }
        if (data_0200F3B0->events[10]) {
            /* CpuFill16(0, ..., 0x200) of both halves of data_03003860,
             * with the SDK's vu16 temporary.  Each fill has its own halfword
             * (sp+0x20, sp+0x22) and takes its address before the zero
             * (add r0, sp, #0x20 at 0x0813C740; mov r0, sp at 0x0813C752). */
            {
                volatile u16 fill = 0;
                func_0814186C((const void *)&fill, data_03003860, 0x01000100);
            }
            {
                volatile u16 fill = 0;
                func_0814186C((const void *)&fill, data_03003860 + 0x100, 0x01000100);
            }
            func_0813EF34(&data_0200F3B0->layers[0], 0);
            func_0813EF34(&data_0200F3B0->layers[1], 0);
            *state = 2;
        }
        break;

    case 2:
        func_0813EC5C(&data_0200F3B0->windows[0], 0);
        func_0813EC5C(&data_0200F3B0->windows[1], 0);
        g_callbacks_0836D4B8[0](data_0200F3B0->timers,
                                sizeof(data_0200F3B0->timers));
        g_callbacks_0836D4B8[0](data_0200F3B0->states,
                                sizeof(data_0200F3B0->states));
        g_callbacks_0836D4B8[0](data_0200F3B0->events,
                                sizeof(data_0200F3B0->events));
        g_callbacks_0836D4B8[0](data_0200F3B0->animation_active,
                                sizeof(data_0200F3B0->animation_active));
        func_08148540();
        func_0813F438();
        func_0813F794();
        func_0813EF2C(&data_0200F3B0->layers[0], 0);
        func_08002824(9);
        func_0813EE20(&data_0200F3B0->layers[1], data_083A9018, 6, 250, 50,
                      4, 1, 1, 2, -1, 0, 0);
        func_0813E1DC(&data_0200F3B0->layers[1], 100, 70, 256, 16);
        *state = 3;
        break;

    case 3:
        for (i = 0; i < 40; i++) {
            if (data_0200F3B0->frame == data_083A9240[i]
                && (!data_0200F3B0->skipping || !data_083A9218[i]))
                data_0200F3B0->events[i] = 1;
        }

        if (data_0200F3B0->events[0]) {
            func_0813EC28(&data_0200F3B0->windows[0], data_083A9018, 0);
            func_0813EF34(&data_0200F3B0->layers[1], 1);
            func_0813F140(&data_0200F3B0->blend, 16, 0, 0xD1, 60);
            data_0200F3B0->events[0] = 0;
        }
        if (data_0200F3B0->events[1]) {
            func_0813EBC0(&data_0200F3B0->windows[0], data_083A9018, 0, 0);
            func_0813EC04(&data_0200F3B0->windows[0], data_083A9020, 180);
            data_0200F3B0->events[1] = 0;
        }
        if (data_0200F3B0->events[3]) {
            func_0813F140(&data_0200F3B0->blend, 0, 16, 0xD1, 40);
            data_0200F3B0->events[3] = 0;
        }
        if (data_0200F3B0->events[2]) {
            u16 position[4];

            func_0813EC64(&data_0200F3B0->windows[0], position);
            position[0] -= 16;
            position[1] -= 16;
            position[2] += 16;
            position[3] += 16;
            func_0813EF38(&data_0200F3B0->layers[1], position);
        }
        if (data_0200F3B0->events[4]) {
            func_0813EF34(&data_0200F3B0->layers[1], 0);
            g_callbacks_0836D4B8[0](data_03000E60.destination, 0x800);
            data_0200F3B0->events[4] = 0;
            data_0200F3B0->events[2] = 0;
            func_0813EC5C(&data_0200F3B0->windows[0], 0);
        }
        if (data_0200F3B0->events[5]) {
            func_0813D4A0(0);
            data_0200F3B0->events[5] = 0;
        }
        if (data_0200F3B0->events[6]) {
            func_0813D4A0(1);
            data_0200F3B0->events[6] = 0;
        }
        if (data_0200F3B0->events[7]) {
            func_0813D4A0(3);
            data_0200F3B0->events[7] = 0;
        }
        if (data_0200F3B0->events[8]) {
            func_0813D4A0(4);
            data_0200F3B0->events[8] = 0;
        }
        if (data_0200F3B0->events[9]) {
            func_0813D4A0(2);
            data_0200F3B0->events[9] = 0;
        }
        if (data_0200F3B0->events[10]) {
            func_0813FCF0();
            func_08002824(2);
            func_0813EE20(&data_0200F3B0->layers[2], data_083A8FF0, 6, 250,
                          25, 4, 1, 1, 2, 1, 136, 16);
            func_0813E1DC(&data_0200F3B0->layers[2], 100, 70, 256, 12);
            func_0813EF34(&data_0200F3B0->layers[2], 1);
            func_0813EBC0(&data_0200F3B0->windows[1], data_083A9028, 1, 0);
            func_0813EC28(&data_0200F3B0->windows[1], data_083A9028, 0);
            func_0813F140(&data_0200F3B0->blend, 16, 0, 0xD2, 40);
            g_control_flags_03000940.winin_lo &= ~0x20;
            g_control_flags_03000940.winin_hi |= 0x20;
            data_0200F3B0->events[10] = 0;
        }
        if (data_0200F3B0->events[11]) {
            data_0200F3B0->events[11] = func_0813DD58(
                1, 180, data_0200F3B0->timers[1], -136, -16, -96, 24);
            data_0200F3B0->timers[1]++;
        }
        if (data_0200F3B0->events[12]) {
            func_0813F140(&data_0200F3B0->blend, 0, 16, 0xD2, 40);
            g_control_flags_03000940.winin_lo &= ~0x20;
            g_control_flags_03000940.winin_hi |= 0x20;
            data_0200F3B0->events[12] = 0;
        }
        if (data_0200F3B0->events[13]) {
            func_0813EF34(&data_0200F3B0->layers[2], 0);
            g_callbacks_0836D4B8[0](data_03000E80.destination, 0x800);
            data_0200F3B0->events[13] = 0;
            func_0813EC5C(&data_0200F3B0->windows[1], 0);
        }
        if (data_0200F3B0->events[14]) {
            func_0813D4A0(5);
            data_0200F3B0->events[14] = 0;
        }
        if (data_0200F3B0->events[15]) {
            func_0813D4A0(6);
            data_0200F3B0->events[15] = 0;
        }
        if (data_0200F3B0->events[16]) {
            func_0813EE18(data_0200F3B0->animations[6], 2);
            data_0200F3B0->events[16] = 0;
        }
        if (data_0200F3B0->events[17]) {
            func_0813F898();
            func_08002824(2);
            func_0813EE20(&data_0200F3B0->layers[1], data_083A8FF8, 6, 250,
                          25, 4, 1, 1, 2, 0, 32, 40);
            func_0813E1DC(&data_0200F3B0->layers[1], 100, 70, 256, 12);
            func_0813EF34(&data_0200F3B0->layers[1], 1);
            func_0813EBC0(&data_0200F3B0->windows[0], data_083A9030, 0, 0);
            func_0813EC28(&data_0200F3B0->windows[0], data_083A9030, 0);
            func_0813F140(&data_0200F3B0->blend, 16, 0, 0xD1, 40);
            g_control_flags_03000940.winin_hi &= ~0x20;
            g_control_flags_03000940.winin_lo |= 0x20;
            data_0200F3B0->events[17] = 0;
        }
        if (data_0200F3B0->events[18]) {
            data_0200F3B0->events[18] = func_0813DD58(
                0, 240, data_0200F3B0->timers[2], -32, -40, -32, 8);
            data_0200F3B0->timers[2]++;
        }
        if (data_0200F3B0->events[19]) {
            g_control_flags_03000940.winin_hi &= ~0x20;
            g_control_flags_03000940.winin_lo |= 0x20;
            func_0813F140(&data_0200F3B0->blend, 0, 16, 0xD1, 40);
            g_control_flags_03000940.winin_hi |= 0x20;
            g_control_flags_03000940.winin_lo |= 0x20;
            data_0200F3B0->events[19] = 0;
        }
        if (data_0200F3B0->events[20]) {
            func_0813EF34(&data_0200F3B0->layers[1], 0);
            func_0813EC5C(&data_0200F3B0->windows[0], 0);
            g_callbacks_0836D4B8[0](data_03000E60.destination, 0x800);
            data_0200F3B0->events[20] = 0;
        }
        if (data_0200F3B0->events[21]) {
            func_0813D4A0(7);
            data_0200F3B0->events[21] = 0;
        }
        if (data_0200F3B0->events[22]) {
            func_0813D4A0(8);
            data_0200F3B0->events[22] = 0;
        }
        if (data_0200F3B0->events[23]) {
            func_0813F934();
            func_08002824(11);
            func_0813EE20(&data_0200F3B0->layers[2], data_083A9000, 6, 250,
                          50, 4, 1, 1, 2, 1, 88, 8);
            func_0813E1DC(&data_0200F3B0->layers[2], 100, 70, 256, 16);
            func_0813EF34(&data_0200F3B0->layers[2], 1);
            func_0813EBC0(&data_0200F3B0->windows[1], data_083A9038, 1, 0);
            func_0813EC28(&data_0200F3B0->windows[1], data_083A9038, 0);
            func_0813F140(&data_0200F3B0->blend, 16, 0, 0xD2, 60);
            data_0200F3B0->events[23] = 0;
        }
        if (data_0200F3B0->events[24]) {
            data_0200F3B0->events[24] = func_0813DD58(
                1, 240, data_0200F3B0->timers[3], -88, -8, -104, -32);
            data_0200F3B0->timers[3]++;
        }
        if (data_0200F3B0->events[25]) {
            func_0813F140(&data_0200F3B0->blend, 0, 16, 0xD2, 60);
            data_0200F3B0->events[25] = 0;
        }
        if (data_0200F3B0->events[26]) {
            func_0813EF34(&data_0200F3B0->layers[2], 0);
            func_0813EC5C(&data_0200F3B0->windows[1], 0);
            g_callbacks_0836D4B8[0](data_03000E80.destination, 0x800);
            data_0200F3B0->events[26] = 0;
        }
        if (data_0200F3B0->events[27]) {
            func_0813D4A0(9);
            data_0200F3B0->events[27] = 0;
        }
        if (data_0200F3B0->events[28]) {
            func_0813D4A0(10);
            data_0200F3B0->events[28] = 0;
        }
        if (data_0200F3B0->events[29]) {
            func_0813D4A0(11);
            data_0200F3B0->events[29] = 0;
        }
        if (data_0200F3B0->events[30]) {
            func_0813D4A0(12);
            data_0200F3B0->events[30] = 0;
        }
        if (data_0200F3B0->events[31]) {
            func_0813F9F8();
            data_0200F3B0->events[31] = 0;
        }
        if (data_0200F3B0->events[32]) {
            func_0813EBC0(&data_0200F3B0->windows[0], data_083A9040, 0, 0);
            func_0813EC04(&data_0200F3B0->windows[0], data_083A9048, 180);
            func_0813F140(&data_0200F3B0->blend, 16, 0, 0xD1, 100);
            data_0200F3B0->events[32] = 0;
        }
        if (data_0200F3B0->events[34]) {
            func_0813FAA0();
            data_0200F3B0->events[34] = 0;
        }
        if (data_0200F3B0->events[35]) {
            func_08148600(func_08147AD0(0, 96, 60));
            func_08148600(func_08147AD0(256, 96, 60));
            func_08148600(func_08147AD0(400, 48, 60));
            func_08148600(func_08147AD0(254, 1, 60));
            func_0813EE18(data_0200F3B0->animations[15], 2);
            func_0813EBC0(&data_0200F3B0->windows[0], data_083A9048, 0, 0);
            func_0813EC04(&data_0200F3B0->windows[0], data_083A9050, 60);
            data_0200F3B0->events[35] = 0;
        }
        if (data_0200F3B0->events[33]) {
            data_0200F3B0->events[33] = func_0813DD58(
                0, 180, data_0200F3B0->timers[10], -10, -40, -64, -24);
            data_0200F3B0->timers[10]++;
        }
        if (data_0200F3B0->events[36]) {
            func_0813D4A0(13);
            data_0200F3B0->events[36] = 0;
        }
        if (data_0200F3B0->events[38]) {
            func_0813D4A0(15);
            data_0200F3B0->events[38] = 0;
        }
        if (data_0200F3B0->events[37]) {
            func_0813D4A0(14);
            data_0200F3B0->events[37] = 0;
        }
        if (data_0200F3B0->events[39]) {
            *state = 0xFF;
            data_0200F3B0->events[39] = 0;
        }
        break;

    case 4:
        data_0300280C = 1;
        func_08148540();
        g_state_0200F390 = 0xFF;
        func_0813C0D8(data_0200F3B0);
        func_08000D90(0);
        func_08000D90(3);
        func_08006B9C(&data_0200F3A0);
        break;

    case 0xFF:
        func_08148540();
        g_state_0200F390 = 2;
        func_0813C0D8(data_0200F3B0);
        func_08000D90(0);
        func_08000D90(3);
        func_08006B9C(&data_0200F3A0);
        break;
    }

    func_0813E348(&data_0200F3B0->layers[0], 100, 64, 256);
    func_0813E348(&data_0200F3B0->layers[1], 100, 70, 256);
    func_0813E348(&data_0200F3B0->layers[2], 100, 70, 256);
    func_0813D518();
    func_0813DB44(&data_0200F3B0->windows[0]);
    func_0813DB44(&data_0200F3B0->windows[1]);
    data_0200F3B0->frame++;
    if (!data_0200F3B0->skipping) {
        if ((data_03000000.pressed & 8) && (u8)func_0814180C() == 1
            && !func_080C9540(0x44)) {
            func_08148540();
            data_0200F3B0->transition = func_08147AD0(0, 0x200, 8);
            func_0813DAFC(data_0200F3B0->transition);
            func_0813F13C(&data_0200F3B0->blend, 0);
            g_control_flags_03000940.bldy_lo = 0;
            data_0200F3B0->skip_timer = 0;
            data_0200F3B0->skipping = 1;
        }
    } else if (++data_0200F3B0->skip_timer > 7) {
        *state = 4;
    }
    func_0813EB64(&data_0200F3B0->blend);
}
