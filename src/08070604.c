/* Complete target [0x08070604, 0x08070A38), 1076 bytes including pools. */
#include "control_flags.h"

typedef struct {
    u8 unknown_00[0x28];
    u16 flags;
    u8 unknown_2A[0x108 - 0x2A];
} Unit08070604;

typedef struct {
    u8 unknown_0000[0x228];
    u16 palettes[0x10][0x10];
    u8 unknown_0428[0x44C - 0x428];
    u8 phase;
    u8 unknown_044D[2];
    u8 saved_phase;
    u8 unknown_0450[0x986 - 0x450];
    u8 saved_unit_index;
    u8 unit_index;
    u8 unknown_0988[0xC1E - 0x988];
    u8 enabled;
    u8 unknown_0C1F[0x1D09 - 0xC1F];
    u8 field_1D09;
    u8 unknown_1D0A[2];
    Unit08070604 *unit;
} Context08070604;

typedef struct {
    u8 unknown_00[0x94];
    u16 flags;
} Globals0200F390;

typedef struct {
    u8 unknown_00[12];
    u8 width;
    u8 height;
    u8 unknown_0e[6];
    u16 *destination;
} Display08070604;

typedef struct {
    u8 unknown_00[4];
    void *entries;
} SharedResource08070604;

extern Context08070604 *data_03002818;
extern u16 data_03003860[];
extern u8 data_030027A4;
extern Unit08070604 *data_030027F4;
extern u32 data_030027D4;
extern Globals0200F390 g_state_0200F390;
extern Unit08070604 g_state_02000080[];
extern Display08070604 data_030008B0, data_03000990, data_03000E60, data_03000E80;
extern SharedResource08070604 data_03000E30;
extern Table data_03002730, data_03000880;
extern u32 data_03000910[];
extern u8 data_03000EC0[];
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_08003398(void);
extern void func_0807109C(u32);
extern void func_08087160(void);
extern void func_08087300(void);
extern const u8 *func_080CBA3C(u8 index);
extern void func_0807408C(void);
extern void func_08006A7C(Table *, u32 *, u8 *, u8);
extern u8 func_08071704(Unit08070604 *unit, u8 selector);
extern u8 func_080C95A8(u16 index);
extern void func_080C95C0(u16, u32);
extern u8 func_080C8240(void *unit);
extern void func_08006AF8(Table *table, u8 index, u32 value, u8 flags);
extern void func_0807E37C(void);
extern void func_0807F168(void);
extern void func_08071374(void);
extern void func_0807411C(u8, u8 *);
extern void func_080888B4(u8, u8 *);
extern void func_08087FB8(u8, u8 *);
extern void func_08087F0C(u8, u8 *);
extern void func_0808B288(u8, u8 *);
extern void func_080069F4(Table *, u8);
extern void func_0804C834(void *, s32);
extern void func_08006B5C(Table *);
extern void func_08006B8C(Table *, u8);
extern void func_08071234(u32);

void func_08070604(u8 index, u8 *phase)
{
    u16 clear_low;
    u16 clear_high;
    u16 fill_0;
    u16 fill_1;
    u16 fill_2;
    u16 fill_3;
    s32 i;

    data_03002818->saved_phase = *phase;
    switch (*phase) {
    case 0:
        clear_low = 0;
        func_0814186C(&clear_low, data_03003860, 0x01000100);
        clear_high = 0;
        func_0814186C(&clear_high, data_03003860 + 0x100, 0x01000100);
        func_08003398();
        *phase = 3;
        break;
    case 4:
        *phase = 3;
        break;
    case 3:
        data_030027A4 = 0xFF;
        func_0807109C(1);
        func_08087160();
        func_08087300();
        func_08003398();
        for (i = 14; i <= 15; i++)
            func_0814186C(func_080CBA3C(i), data_03002818->palettes[i], 0x10);
        func_08003398();
        func_0807408C();
        g_control_flags_03000940.bg0vofs = g_control_flags_03000940.bg1vofs = 0;
        g_control_flags_03000940.bg0hofs = g_control_flags_03000940.bg1hofs = 0;
        data_03002818->unit = data_030027F4;
        data_03002818->field_1D09 = 0;
        data_03002818->enabled = 0xFF;
        func_08006A7C(&data_03002730, data_03000910, data_03000EC0, 8);
        func_08071704(data_03002818->unit, !(data_03002818->unit->flags & 0x8000));
        switch (func_080C95A8(0x33)) {
        case 0:
            data_03002818->phase = 1;
            if (g_state_0200F390.flags & 2)
                data_030027D4 = 0;
            if (func_080C8240(data_03002818->unit) == 0
                && (g_state_0200F390.flags & 2)
                && !(data_03002818->unit->flags & 0x2000)) {
                data_03002818->unit_index =
                    ((u32)data_030027F4 - (u32)g_state_02000080) / sizeof(Unit08070604);
                data_03002818->saved_unit_index = data_03002818->unit_index;
                func_08006ADC(&data_03002730, 0, (u32)func_0807E37C);
            } else {
                func_0814186C(func_080CBA3C(5), data_03002818->palettes[5], 0x10);
                func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            }
            break;
        /* Cases 1-5 do the same thing, but the ROM's table at 0x08070768 keeps
           three blocks for them: case 2 at 0x08070844, case 4 at 0x08070858,
           cases 1, 3 and 5 at 0x0807086C. */
        case 1:
            data_03002818->phase = 1;
            data_030027D4 = 0;
            func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            break;
        case 2:
            data_03002818->phase = 1;
            data_030027D4 = 0;
            func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            break;
        case 3:
            data_03002818->phase = 1;
            data_030027D4 = 0;
            func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            break;
        case 4:
            data_03002818->phase = 1;
            data_030027D4 = 0;
            func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            break;
        case 5:
            data_03002818->phase = 1;
            data_030027D4 = 0;
            func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            break;
        default:
            func_080C95C0(0x33, 6);
            data_03002818->phase = 1;
            data_030027D4 = 0;
            func_08006ADC(&data_03002730, 0, (u32)func_0807F168);
            break;
        }
        func_08006ADC(&data_03002730, 1, (u32)func_08071374);
        func_08006ADC(&data_03002730, 2, (u32)func_08071374);
        func_08006ADC(&data_03002730, 3, (u32)func_08071374);
        func_08006AF8(&data_03002730, 4, (u32)func_0807411C, 3);
        func_08006ADC(&data_03002730, 7, (u32)func_08071374);
        if (data_030027D4)
            func_08006AF8(&data_03002730, 5, (u32)func_080888B4, 1);
        else
            func_08006ADC(&data_03002730, 5, (u32)func_080888B4);
        func_08006ADC(&data_03002730, 6, (u32)func_08087FB8);
        func_08006ADC(&data_03000880, 0, (u32)func_08087F0C);
        func_08006ADC(&data_03000880, 1, (u32)func_0808B288);
        *phase = 5;
        break;
    case 5:
        func_080069F4(&data_03002730, 8);
        *phase = data_03002818->saved_phase;
        break;
    case 0xFE:
        fill_0 = 1;
        func_0814186C(&fill_0, data_030008B0.destination,
                      (data_030008B0.width * data_030008B0.height) | 0x01000000);
        fill_1 = 1;
        func_0814186C(&fill_1, data_03000990.destination,
                      (data_03000990.width * data_03000990.height) | 0x01000000);
        fill_2 = 0;
        func_0814186C(&fill_2, data_03000E60.destination,
                      (data_03000E60.width * data_03000E60.height) | 0x01000000);
        fill_3 = 0;
        func_0814186C(&fill_3, data_03000E80.destination,
                      (data_03000E80.width * data_03000E80.height) | 0x01000000);
        func_0804C834(data_03000E30.entries, 0x40);
        func_08006B5C(&data_03002730);
        func_08006B8C(&data_03000880, 0);
        func_08006B8C(&data_03000880, 1);
        func_08071234(1);
        *phase = 0xFF;
        break;
    case 0xFF:
        /* The finished state that case 0xFE sets.  The ROM tests it on its
           own: 0x08070642-0x08070646 sends phase values above 0xFE to the end. */
        break;
    }
}
