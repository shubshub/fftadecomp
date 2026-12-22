#include "ffta.h"
#include "control_flags.h"

// 081208C8: complete 812-byte target [0x081208C8, 0x08120BF4), including its literal pools.
// Task callback: in phase 0x100, R opens the window of phase 0x106; without R a full map overview follows.

typedef struct {
    u16 phase;
} TaskRequest;

typedef struct {
    u16 pressed;
    u16 held;
} Input;

typedef union {
    s16 values[6];
    struct {
        s16 left, top, right, bottom;
        u16 width, height;
    } rect;
} MapBounds;

typedef struct {
    u8 unknown_00[4];
    s16 x;
    s16 y;
    u8 size;
    u8 unknown_09;
    u8 saved[0x202];
    void *fade;
    void *window;
    void *first;
    void *second;
} State;

extern Input data_03000000;
extern u8 data_03003862[];
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void *func_080D3904(void);
extern void func_0801E2A4(void);
extern u32 func_08003A74(u32 packed);
extern u32 func_08003A80(u32 packed);
extern void func_080034B8(u16 control, u8 layer);
extern void func_08003508(s16 coordinate, u8 layer);
extern void func_08003558(s16 coordinate, u8 layer);
extern u16 func_080035A8(u8 index);
extern u16 func_080035D0(u8);
extern void func_08003620(u8);
extern u8 func_0801BDB0(void);
extern void func_0801E6F0(u16 *x, u16 *y);
extern u16 func_0801BA20(s16 x, s16 y, u16 speed);
extern void func_0801CAE0(s16 *out);
extern void *func_080D89D0(u8, u8, u8, u8, u16, u16, void *, void *, u16,
                           u8, u8, u8, u8, void *);
extern void *func_080D8AEC(void *);
extern void *func_080D9B64(void *);
extern void *func_080DAD94(u16, u16, u8, void *);
extern void *func_080DAE44(void *);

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

/* Map size class from the map height in tiles: over 47 rows 0, over 31 rows 1,
 * else 2. */
static inline void get_map_size(u8 *size)
{
    MapBounds bounds;

    get_map_bounds(&bounds);
    clamp_height(&bounds);
    if (bounds.rect.height >> 3 > 0x2F)
        *size = 0;
    else if (bounds.rect.height >> 3 > 0x1F)
        *size = 1;
    else
        *size = 2;
}

int func_081208C8(void *parent, TaskRequest *request, State *state)
{
    u16 x;
    u16 y;
    u8 ready;

    switch (request->phase) {
    case 0:
    case 1:
        break;
    case 0x100:
        if (data_03000000.pressed & 0x100) {
            request->phase = 0x106;
            break;
        }
        func_0801E6F0(&x, &y);
        state->x = x;
        state->y = y;
        func_0801BA20(x, -160, 4);
        get_map_size(&state->size);
        state->fade = func_080D89D0(0, 0, 0, 0x10, 0x240, 0x1B8, (void *)0x0600C800,
                                    (void *)0x06005800, 0x3FF, 0, 0, 0x40, 0x40, parent);
        request->phase++;
        break;
    case 0x101:
        ready = 1;
        if (func_0801BDB0())
            ready = 0;
        state->fade = func_080D8AEC(state->fade);
        if (state->fade)
            ready = 0;
        if (!ready)
            break;
        func_0814186C(data_03003862, state->saved, 0x5F);
        func_0814186C(func_080D3904(), data_03003862, 0x5F);
        func_080034B8(func_08003A74(0x06005800) | func_08003A80(0x06008000), 2);
        func_08003508(0, 2);
        func_08003558(0, 2);
        g_control_flags_03000940.display |= func_080035A8(2);
        request->phase++;
        break;
    case 0x102:
        request->phase++;
        break;
    case 0x103:
        if (!(data_03000000.held & 1))
            break;
        g_control_flags_03000940.display &= ~func_080035A8(2);
        func_08003620(0);
        request->phase++;
        break;
    case 0x104:
        func_0801BA20(state->x, state->y, 4);
        func_0814186C(state->saved, data_03003862, 0x5F);
        func_0801E2A4();
        g_control_flags_03000940.display &= 0xDFFF;
        request->phase++;
        break;
    case 0x105:
        if (func_0801BDB0())
            break;
        state->first = func_080D9B64(state->first);
        if (state->first)
            break;
        state->second = func_080D9B64(state->second);
        if (state->second)
            break;
        request->phase = 2;
        break;
    case 0x106:
        state->window = func_080DAD94(120, 80, 0, parent);
        g_control_flags_03000940.winin_lo = 0x3F & ~(func_080035D0(1) | func_080035D0(0));
        g_control_flags_03000940.winin_hi = 0x3F & ~(func_080035D0(1) | func_080035D0(0));
        g_control_flags_03000940.winout_lo = 0x3F;
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 0xFF;
        g_control_flags_03000940.win1h_hi = 0;
        g_control_flags_03000940.win1h_lo = 0;
        g_control_flags_03000940.win1v_hi = 0;
        g_control_flags_03000940.win1v_lo = 0xFF;
        g_control_flags_03000940.display |= 0x6000;
        request->phase++;
        break;
    case 0x107:
        state->window = func_080DAE44(state->window);
        if (state->window)
            break;
        g_control_flags_03000940.display &= 0x9FFF;
        request->phase = 2;
        break;
    }
    return 0;
}
