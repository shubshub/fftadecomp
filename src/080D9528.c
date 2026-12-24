#include "ffta.h"

// Complete target: [0x080D9528, 0x080D963A), 274 bytes, including the
// literal pool.  Starts a scroll effect on one background coordinate, as
// src/080D9488.c does, with the effect mode the command names: mode 1 fills a
// second line table of the effect, mode 2 three more, from the scroll shadows
// that follow the coordinate's own.

typedef struct {
    u16 *registers[8];
} ScrollRegisters;

typedef struct {
    s16 *shadows[8];
} ScrollShadows;

typedef struct {
    u16 state;
    u8 unknown_02[0x12];
    u16 background;
    u16 coordinate;
    u16 mode;
} ScrollCommand;

typedef struct {
    u8 stop_requested;
    u8 unknown_01[3];
    void *object;
    u8 mode;
    u8 background;
    u8 coordinate;
} ScrollCommandState;

extern const ScrollRegisters data_08149AD4;
extern const ScrollShadows data_08149AF4;
extern void *func_0800CE08(u8 mode, s16 value, u16 *reg);
extern void *func_0800DA48(void *object, u8 mode, u8 index);
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_0800C668(void *object);
extern void func_0800C6C0(void *object);

u32 func_080D9528(void *task, ScrollCommand *command, ScrollCommandState *state)
{
    switch (command->state) {
    case 0: {
        ScrollRegisters registers = data_08149AD4;
        ScrollShadows shadows = data_08149AF4;
        s16 *shadow;
        u8 index;
        u8 count;
        u8 i;
        u16 fill;

        state->background = command->background;
        state->coordinate = command->coordinate;
        state->mode = command->mode;
        index = state->background << 1;
        index |= state->coordinate;
        shadow = shadows.shadows[index];
        state->object = func_0800CE08(state->mode, *shadow,
                                      registers.registers[index]);
        if (state->mode == 0)
            break;
        count = 1;
        if (state->mode == 2)
            count = 3;
        for (i = 0; i < count; i++) {
            u8 part;
            void *destination;

            /* The ROM tests the mode (0x080D95C2) and the first part
             * (0x080D95C6) one after the other. */
            if (state->mode == 1)
                part = 1;
            else if (i == 0)
                part = 1;
            else if (i == 1)
                part = 2;
            else
                part = 3;
            destination = func_0800DA48(state->object, state->mode, part);
            fill = *shadows.shadows[index + i + 1];
            func_0814186C(&fill, destination, 0x010000A0);
        }
        break;
    }
    case 1:
        func_0800C668(state->object);
        break;
    case 0x100:
        if (state->stop_requested) {
            func_0800C6C0(state->object);
            command->state++;
        }
        break;
    case 0x101:
        command->state = 2;
        break;
    }
    return 0;
}
