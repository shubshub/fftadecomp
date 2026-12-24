#include "ffta.h"

/* Complete target 0x080D791C..0x080D7A70, 340 bytes including literal pools.
 * The task callback func_080D7A70 (src/080D7A70.c) registers.  It works
 * through a list of transfer entries: for each one it clears the output
 * buffer when the entry's flag 1 asks for it, unpacks the entry's data
 * (func_080D758C), sets up the transfer (func_080D7798) and copies it a part
 * per call (func_080D7864).  After the last entry it lets one call pass
 * (state 0x103) and releases both buffers in the next (state 0x104).  It
 * returns 0 on every path. */

struct Task;
struct Scheduler;

struct Data {
    u8 kind;
    u8 flags;
    u16 size;
    const void *data;
    void *destination;
};

struct Request {
    u16 state;
    u8 unknown_02[2];
    const struct Data *data;
    u8 unknown_08[12];
    u16 count;
    u8 unknown_16[6];
};

struct Effect {
    const struct Data *entries;
    u16 delay;
    u8 count;
    u8 index;
    u32 first_offset;
    u32 second_offset;
    u16 scale;
    u16 unknown_12;
    u32 remaining;
    const void *source;
    void *destination;
    void *buffer;
    void *output;
};

extern struct Scheduler *data_0200F430;

extern void *func_08005B00(struct Scheduler *scheduler, u32 size);
extern void func_08005B0C(struct Scheduler *scheduler, void *allocation);
extern void *func_0800A654(u32 size);
extern void func_0800A668(void *allocation);
extern u8 func_080D758C(struct Effect *effect);
extern u8 func_080D7798(struct Effect *effect);
extern u8 func_080D7864(struct Effect *effect);
extern void func_08141868(const void *source, void *destination, u32 control);

/* The SDK's CpuFastFill (pret include/gba/macro.h), as src/0801A15C.c
 * writes it: func_08141868 is CpuFastSet and 0x01000000 is
 * CPU_FAST_SET_SRC_FIXED.  Each of the three fills below stores its value to
 * its own word: sp+0 at 0x080D79B8, sp+4 at 0x080D79D0 and sp+8 at
 * 0x080D79B0. */
#define CpuFastFill(value, dest, size)                                    \
{                                                                         \
    volatile u32 tmp = (volatile u32)(value);                             \
    func_08141868((void *)&tmp, (dest),                                   \
        0x01000000 | ((size) / (32 / 8) & 0x1FFFFF));                     \
}

int func_080D791C(struct Task *task, struct Request *request,
                  struct Effect *effect)
{
    switch (request->state) {
    case 0:
        effect->entries = request->data;
        effect->count = request->count;
        effect->buffer = func_08005B00(data_0200F430, 0x3000);
        effect->output = func_0800A654(0x4000);
        break;
    case 1:
        /* Nothing to do: the ROM tests state 1 on its own (0x080D7930). */
        break;
    case 0x100:
        effect->source = 0;
        if (effect->entries[effect->index].flags & 1) {
            switch (effect->entries[effect->index].kind) {
            case 4:
                CpuFastFill(0x03FF03FF, effect->output, 0x4000);
                break;
            case 5:
                CpuFastFill(0xFFFFFFFF, effect->output, 0x4000);
                break;
            default:
                CpuFastFill(0, effect->output, 0x4000);
                break;
            }
        }
        request->state = 0x101;
        if (func_080D758C(effect))
            break;
        /* fall through */
    case 0x101:
        if (!func_080D7798(effect))
            break;
        request->state = 0x102;
        /* fall through */
    case 0x102:
        if (!func_080D7864(effect))
            break;
        if (++effect->index == effect->count)
            request->state = 0x103;
        else
            request->state = 0x100;
        break;
    case 0x103:
        effect->delay = 1;
        request->state++;
        break;
    case 0x104:
        if (--effect->delay == 0) {
            func_08005B0C(data_0200F430, effect->buffer);
            effect->buffer = 0;
            func_0800A668(effect->output);
            effect->output = 0;
            request->state = 2;
        }
        break;
    }
    return 0;
}
