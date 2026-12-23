#include "ffta.h"

/* Complete Thumb function [0x08110FE0, 0x081112A0), 704 bytes including the
 * literal pools: a phased window task (phases 0, 1, 0x100-0x107).
 * Shares the Request/scheduler shape of src/0810FBF8.c. */
typedef struct {
    u16 phase;
    u16 unknown_02;
    void *argument;
    u8 unknown_08[0xC];
    s16 unknown_14;
    u16 mode;
} Request;

typedef struct {
    u8 unknown_00[4];
    u8 delay;
    u8 size;
    u8 flags;
    u8 mode;
    u8 unknown_08[0x200];
    void *task0;
    void *task1;
    void *task2;
    void *window;
    void *object;
    void *argument;
    void *task3;
    void *task4;
} State;

typedef struct {
    u32 unknown_00;
    void *flags;
    void *argument;
    u8 unknown_0C[8];
    u16 size;
    u8 unknown_16[6];
} Descriptor;

typedef union {
    s16 values[6];
    struct {
        s16 left, top, right, bottom;
        u16 width, height;
    } rect;
} MapBounds;

typedef u32 (*TaskCallback)(void *task, void *request, void *payload);

extern const u8 data_083A2E70[];
extern u8 data_0600CC00[];
extern u8 data_06005000[];
extern u32 func_0810FD78(void *task, void *request, void *payload);
extern u32 func_081101DC(void *task, void *request, void *payload);
extern u32 func_08110888(void *task, void *request, void *payload);
extern void *func_08005B6C(TaskCallback callback, u16 payload_size,
                           void *descriptor, void *parent);
extern void *func_080E03F8(void *, const void *, u32, u32, u32, void *);
extern void *func_080E05DC(void *);
extern void *func_080E051C(void *);
extern void *func_080DFD68(u8, s16, void *);
extern void *func_080DFED8(void *);
extern void *func_08115AE4(void *, u8, void *);
extern void *func_08115B40(void *);
extern void func_080D38B4(void);
extern void func_0801CAE0(s16 *);

extern void *func_080D89D0(u8, u8, u8, u8, u16, u16, void *, void *, u16,
                           u8, u8, u8, u8, void *);
extern void *func_080D8AEC(void *);

/* Shared text with src/08112AEC.c and src/08113FEC.c. */
static inline void get_map_bounds(MapBounds *bounds)
{
    func_0801CAE0(bounds->values);
}

/* The map height, or 0x137 when it is 0x138 or more.  Nothing reads the
 * result.  Both ROM functions keep only the compare's operand loads after
 * func_0801CAE0: movs r2, #0x9c; lsls r2, r2, #1; ldrh r1, [r0, #0xa] at
 * 0x0812096E-0x08120972 (081208C8) and 0x08111122-0x08111126 (08110FE0).
 * Neither compares r1 with r2, branches on them or decrements r2: the else
 * arm leaves no instruction, and both registers are written again before
 * any read (from 0x081209B2; from 0x0811112A). */
static inline u32 clamp_height(MapBounds *b)
{
    u32 height = 0x138;

    if (b->rect.height < height)
        height = b->rect.height;
    else
        height--;
    return height;
}

u32 func_08110FE0(void *owner, Request *request, State *state)
{
    Descriptor first;
    MapBounds bounds;
    Descriptor second;
    Descriptor third;
    u32 kind;
    /* u8, as func_080D89D0 takes both.  The ROM builds table_index in r2
     * (0x08111134, 0x08111140, 0x08111148) and copies it to r1 for the
     * call (adds r1, r2, #0 at 0x08111180). */
    u8 table_index;
    u8 height;
    u32 rows;
    u8 *p;
    s32 y;

    switch (request->phase) {
    case 0:
        state->mode = request->mode;
        state->argument = request->argument;
        kind = 7;
        if (state->mode)
            kind = 0;
        state->object = func_080E03F8(state->argument, data_083A2E70, kind, 4, 0,
                                      owner);
        break;
    case 1:
        func_080D38B4();
        break;
    case 0x100:
        if (state->mode) {
            state->object = func_080E05DC(state->object);
            if (state->object == 0)
                request->phase = 0x105;
        } else {
            if (state->task4 == 0)
                state->task4 = func_080DFD68(1, 30, owner);
            state->object = func_080E05DC(state->object);
            if (state->object == 0) {
                first.flags = &state->flags;
                state->task0 = func_08005B6C(func_0810FD78, 0x44, &first, owner);
                request->phase++;
            }
        }
        break;
    case 0x101:
        state->task4 = func_080DFED8(state->task4);
        if (state->task4 == 0 && state->flags == 1) {
            p = &state->size;
            get_map_bounds(&bounds);
            clamp_height(&bounds);
            rows = bounds.rect.height >> 3;
            if (rows >= 48) {
                table_index = 0;
                height = 0x40;
                *p = 0;
            } else if (rows >= 32) {
                table_index = 4;
                height = 0x30;
                *p = 1;
            } else {
                table_index = 3;
                height = 0x20;
                *p = 2;
            }
            y = bounds.rect.top >> 3;
            state->window = func_080D89D0(3, table_index, 1, 0x10, 0x30, 0xbe,
                                          data_0600CC00, data_06005000, 0xff, 0x14,
                                          y, 0x18, height, owner);
            state->delay = 30;
            request->phase++;
        }
        break;
    case 0x102:
        if (state->delay) {
            if (--state->delay)
                break;
        }
        state->window = func_080D8AEC(state->window);
        if (state->window != 0)
            break;
        state->flags = 2;
        state->task1 = func_08005B6C(func_081101DC, 0x10, &second, owner);
        request->phase++;
        break;
    case 0x103:
        state->task1 = func_080E051C(state->task1);
        if (state->task1 == 0)
            request->phase++;
        break;
    case 0x104:
        third.size = state->size;
        third.flags = &state->flags;
        third.argument = state->argument;
        state->task2 = func_08005B6C(func_08110888, 800, &third, owner);
        request->phase++;
        break;
    case 0x105:
        state->task0 = func_080E051C(state->task0);
        if (state->task0 == 0) {
            state->flags = 6;
            request->phase++;
        }
        break;
    case 0x106:
        state->task2 = func_080E051C(state->task2);
        if (state->task2 == 0) {
            state->task3 = func_08115AE4(state->argument, 1, owner);
            request->phase++;
        }
        break;
    case 0x107:
        state->task3 = func_08115B40(state->task3);
        if (state->task3 == 0)
            request->phase = 2;
        break;
    }
    return 0;
}
