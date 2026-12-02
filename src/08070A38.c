// Complete target [0x08070A38, 0x08070C94), 604 bytes including pools.
#include "ffta.h"
#include "control_flags.h"

typedef struct {
    u8 unknown_000[0x44C];
    u8 phase;
    u8 unknown_44D[2];
    u8 saved_phase;
    u8 unknown_450[0x986 - 0x450];
    u8 previous_slot;
    u8 slot;
    u8 unknown_988[0xC1E - 0x988];
    u8 enabled;
    u8 unknown_C1F[0x1D09 - 0xC1F];
    u8 unit_flag;
    u8 unknown_1D0A[2];
    u8 *unit;
} Context08070A38;

typedef struct {
    u8 unknown_00[0xC];
    u8 width;
    u8 height;
    u8 unknown_0E[6];
    void *destination;
} Layer08070A38;

typedef struct {
    u8 unknown_00[4];
    void *entries;
} SharedResource08070A38;

extern Context08070A38 *data_03002818;
extern u8 data_030027A4;
extern u8 *data_030027F4;
extern u8 g_state_02000080[];
extern SharedResource08070A38 data_03000E30;
extern Table data_03002730, data_03000880;
extern u32 data_03000910[];
extern u8 data_03000EC0[];
extern Layer08070A38 data_030008B0, data_03000990, data_03000E60, data_03000E80;
extern void func_0807109C(u32);
extern void func_08087160(void);
extern void func_08087300(void);
extern void func_0807408C(void);
extern void func_0804C834(void *, s32);
extern void func_08006A7C(Table *, u32 *, u8 *, u8);
extern void func_08006AF8(Table *, u8, u32, u8);
extern void func_0807E37C(u8, u8 *);
extern void func_08071374(void);
extern void func_0807411C(u8, u8 *);
extern void func_080888B4(u8, u8 *);
extern void func_08087FB8(u8, u8 *);
extern void func_08087F0C(u8, u8 *);
extern void func_0808B288(u8, u8 *);
extern void func_080069F4(Table *, u8);
extern void func_08006B5C(Table *);
extern void func_08006B8C(Table *, u8);
extern void func_08071234(u32);
extern void func_0814186C(const void *source, void *destination, u32 control);

void func_08070A38(u8 index, u8 *phase)
{
    data_03002818->saved_phase = *phase;
    switch (*phase) {
    case 0:
        data_030027A4 = 0xFF;
        func_0807109C(1);
        func_08087160();
        func_08087300();
        g_control_flags_03000940.bg0vofs = g_control_flags_03000940.bg1vofs = 0;
        g_control_flags_03000940.bg0hofs = g_control_flags_03000940.bg1hofs = 0;
        func_0807408C();
        data_03002818->unit = data_030027F4;
        data_03002818->unit_flag = 0;
        data_03002818->enabled = 0xFF;
        data_03002818->slot = (u32)(data_030027F4 - g_state_02000080) / 0x108;
        data_03002818->previous_slot = data_03002818->slot;
        func_08006A7C(&data_03002730, data_03000910, data_03000EC0, 8);
        func_08006ADC(&data_03002730, 0, (u32)func_0807E37C);
        func_08006ADC(&data_03002730, 1, (u32)func_08071374);
        func_08006ADC(&data_03002730, 2, (u32)func_08071374);
        func_08006ADC(&data_03002730, 3, (u32)func_08071374);
        func_08006AF8(&data_03002730, 4, (u32)func_0807411C, 3);
        func_08006ADC(&data_03002730, 7, (u32)func_08071374);
        func_08006ADC(&data_03002730, 5, (u32)func_080888B4);
        func_08006ADC(&data_03002730, 6, (u32)func_08087FB8);
        func_08006ADC(&data_03000880, 0, (u32)func_08087F0C);
        func_08006ADC(&data_03000880, 1, (u32)func_0808B288);
        data_03002818->phase = 2;
        *phase = 5;
        break;
    case 5:
        func_080069F4(&data_03002730, 8);
        *phase = data_03002818->saved_phase;
        break;
    case 0xFE:
        /* Four halfword fills through BIOS CpuSet, in the fill idiom of
         * src/08029DD4.c and src/08016A98.c: the slot's address is formed
         * before the value is stored (0x08070BE0-0x08070BE4). */
        {
            u16 fill;
            u16 *p = &fill;
            *p = 1;
            func_0814186C(p, data_030008B0.destination,
                          (data_030008B0.width * data_030008B0.height) | 0x01000000);
        }
        {
            u16 fill;
            u16 *p = &fill;
            *p = 1;
            func_0814186C(p, data_03000990.destination,
                          (data_03000990.width * data_03000990.height) | 0x01000000);
        }
        {
            u16 fill;
            u16 *p = &fill;
            *p = 0;
            func_0814186C(p, data_03000E60.destination,
                          (data_03000E60.width * data_03000E60.height) | 0x01000000);
        }
        {
            u16 fill;
            u16 *p = &fill;
            *p = 0;
            func_0814186C(p, data_03000E80.destination,
                          (data_03000E80.width * data_03000E80.height) | 0x01000000);
        }
        func_0804C834(data_03000E30.entries, 0x40);
        func_08006B5C(&data_03002730);
        func_08006B8C(&data_03000880, 0);
        func_08006B8C(&data_03000880, 1);
        func_08071234(1);
        *phase = 0xFF;
        break;
    }
}
