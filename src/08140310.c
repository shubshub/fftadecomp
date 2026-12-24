// Target 0x08140310, complete [0x08140310, 0x08140636), 806 bytes,
// 331 instructions: a five-phase screen fade/transition step.

#include "control_flags.h"

typedef struct TransferRecord {
    u8 status;
    u8 kind;
    u8 unknown_02[2];
    const void *source;
    void *destination;
    u32 control;
    u8 unknown_10[8];
    struct TransferRecord *next;
} TransferRecord;

typedef struct {
    u16 *control;
    u16 *horizontal_offset;
    u16 *vertical_offset;
    u8 unknown_0c;
    u8 unknown_0d;
    u8 *tiles;
    void *destination;
} Display08140310;

typedef struct PaletteTransition PaletteTransition;

typedef struct {
    u16 phase;
    u16 depth;
} PhaseStack08140310;

typedef struct {
    const void *unknown_00;
    const s32 *unknown_04;
    u8 unknown_08[0x0C];
    const void *graphic;
    const u8 *unknown_18;
    u8 unknown_1c;
    u8 visible;
    u8 unknown_1e[0x0E];
    TransferRecord transfers[4];
    u16 palette[16][16];
    s8 fade;
    u8 unknown_29d[3];
    PaletteTransition *transition;
    s16 timer;
    u8 unknown_2a6[2];
    PhaseStack08140310 machine;
    u16 stack[1];
} Screen08140310;

static inline void PushPhase08140310(PhaseStack08140310 *machine,
                                     Screen08140310 *screen)
{
    screen->stack[machine->depth++] = machine->phase;
}

static inline void PopPhase08140310(Screen08140310 *screen)
{
    PhaseStack08140310 *machine = &screen->machine;

    machine->phase = screen->stack[--machine->depth];
}

typedef void (*BufferFiller08140310)(void *destination, u32 size, u32 value);
typedef void (*BufferCopier08140310)(void *destination, const void *source,
                                     u32 size);

extern BufferFiller08140310 const data_0836D4C0[];
extern BufferCopier08140310 const data_0836D4BC[];
extern u16 data_03003860[];
extern Display08140310 data_030008B0;
extern Display08140310 data_03000990;
extern const u16 data_08998C60[];
extern const u16 data_08998900[];
extern const u8 data_0897D078[];
extern const u8 data_089A5658[];
extern const s32 data_089A55B8[];
extern const u8 data_089951A0[];
extern const u8 data_0899F31C[];
extern const u8 data_0899FB1C[];

extern void func_08000A98(TransferRecord *entry, const void *source,
                          void *destination, u16 count);
extern PaletteTransition *func_08147D2C(u16 start, u16 count, u16 duration,
                                        const u16 *source);
extern PaletteTransition *func_08147AD0(u16 start, u16 count, u16 duration);
extern u32 func_081485D4(PaletteTransition *transition);
extern void *func_081484CC(PaletteTransition *transition);
extern void func_080A946C(Screen08140310 *screen);
extern void func_08001F34(const void *source, s32 x, s32 y, u8 obj_mode,
                          u8 mosaic, u8 color_256, u8 flip_x, u8 flip_y,
                          u32 value, u8 mode, const void *transform);

static inline void LoadFadePalette08140310(Screen08140310 *screen)
{
    data_0836D4BC[0](data_03003860, screen->palette[15 - (screen->fade >> 1)], 0x20);
}

u32 func_08140310(Screen08140310 *screen, u8 skip)
{
    const void *graphic;
    s32 i;

    switch (screen->machine.phase) {
    case 0:
        {
            /* Each callback table's base is held in a register across its calls: the filler table
               is loaded into r6 at 0x08140350 and read at 0x08140358 and 0x08140368, and the copier
               table is loaded at 0x08140374, after both fills, and read at 0x0814037A and 0x0814038A.
               Indexing the tables directly at each call does not reproduce these bytes. */
            const BufferFiller08140310 *fill = data_0836D4C0;
            const BufferCopier08140310 *copy;

            fill[0](data_03003860 + 0x100, 0x200, 0xFF);
            fill[0](data_03003860, 0x200, 0xFF);
            copy = data_0836D4BC;
            copy[0](data_03003860, data_08998C60, 0x200);
            copy[0](screen->palette, data_08998C60, 0x200);
        }
        screen->transition = func_08147D2C(0x100, 0x100, 0x10, data_08998900);
        func_08000A98(&screen->transfers[0], data_0897D078, (void *)0x06010000,
                      0x4000);
        screen->visible = 1;
        screen->unknown_00 = data_089A5658;
        screen->unknown_04 = data_089A55B8;
        screen->unknown_18 = (const u8 *)data_089A55B8 + data_089A55B8[0];
        for (i = 0; i < 32; i++)
            func_080A946C(screen);
        g_control_flags_03000940.bldcnt_lo = 0x48;
        g_control_flags_03000940.bldcnt_hi = 0x34;
        g_control_flags_03000940.bldalpha_lo = 8;
        g_control_flags_03000940.bldalpha_hi = 8;
        screen->machine.phase = 2;
        PushPhase08140310(&screen->machine, screen);
        screen->machine.phase = 1;
        break;
    case 1:
        func_08000A98(&screen->transfers[1], data_089951A0,
                      data_030008B0.tiles, 0x16F0);
        func_08000A98(&screen->transfers[2], data_0899F31C,
                      data_030008B0.destination, 0x400);
        func_08000A98(&screen->transfers[3], data_0899FB1C,
                      data_03000990.destination, 0x400);
        PopPhase08140310(screen);
        break;
    case 2:
        graphic = screen->graphic;
        func_080A946C(screen);
        if (screen->transition && func_081485D4(screen->transition)) {
            func_081484CC(screen->transition);
            screen->transition = 0;
        }
        if (skip && screen->transition == 0)
            screen->timer = 0x60;
        if (screen->timer < 0x60)
            screen->timer++;
        else if (screen->transition == 0) {
            screen->transition = func_08147AD0(0x100, 0x100, (skip ? 0x20 : 0x30));
            screen->machine.phase = 3;
        }
        if (!screen->visible || (skip && screen->timer >= 0x60)) {
            if (graphic && screen->graphic == 0)
                screen->graphic = graphic;
            screen->machine.phase = 3;
        }
        if (screen->graphic)
            func_08001F34(screen->graphic, 0x78, 0x70, 0, 0, 1, 0, 0, 0, 0, 0);
        break;
    case 3:
        graphic = screen->graphic;
        func_080A946C(screen);
        if (screen->fade < 32 && (!skip || screen->fade != 0)) {
            LoadFadePalette08140310(screen);
            screen->fade++;
        }
        if (func_081485D4(screen->transition) && (skip || screen->fade >= 32)) {
            func_081484CC(screen->transition);
            screen->machine.phase = 4;
            break;
        }
        if (!screen->visible && graphic && screen->graphic == 0)
            screen->graphic = graphic;
        if (screen->graphic)
            func_08001F34(screen->graphic, 0x78, 0x70, 0, 0, 1, 0, 0, 0, 0, 0);
        break;
    case 4:
        return 0;
    }
    return 1;
}
