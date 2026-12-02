#include "ffta.h"
#include "control_flags.h"

/* Complete [0x0810EF0C, 0x0810FAF8): 3052 bytes, 1316 instructions, including
 * literal pools.  Task callback that func_0810FBF8 schedules with a 488-byte
 * payload: a background scroll-in, then a wobbling circular window that opens,
 * shrinks and is reshaped from the data_083A2DDC row tables, and finally the
 * restore of the palette it saved in phase 0x100. */

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *argument;
} Request;

/* The child's request: func_0810EC04 reads only +4 (0x0810EC6A). */
typedef struct {
    u16 phase;
    u16 unknown_02;
    u8 *done;
    u8 unknown_08[0x14];
} Descriptor;

typedef union {
    s16 values[6];
    struct {
        s16 left, top, right, bottom;
        u16 width, height;
    } rect;
} MapBounds;

typedef struct {
    s16 current;
    s16 remaining;
    s16 error;
    s16 step;
    s16 period;
    s16 distance;
} InterpolationState;

/* One WIN0H row of the window task's scanline payload, as src/0811435C.c
 * declares it.  volatile: the ROM loads each edge just before it stores it and
 * never uses the value (0x0810F6DE, 0x0810F6E6, 0x0810F850, 0x0810F858). */
typedef struct __attribute__((packed)) {
    volatile u8 right : 8;
    volatile u8 left : 8;
} WindowLine;

/* A row table of data_083A2DDC: a row count, then a left and right edge per
 * row.  The ROM reads the count a byte at a time (0x0810F6C2, 0x0810F6C4)
 * and compares it unsigned (bhs at 0x0810F6CC), and it addresses the rows
 * from the table + 2 and + 3 (0x0810F6CE, 0x0810F6D0). */
typedef struct __attribute__((packed)) {
    u16 count;
    struct __attribute__((packed)) {
        u8 left;
        u8 right;
    } rows[1];
} WindowShape;

typedef struct {
    s16 x;
    s16 y;
    u16 timer;
    u8 x_phase;
    u8 y_phase;
    u16 palette[0x60];
    u8 unknown_C8[0xC0];
    s16 bg_x;
    s16 bg_y;
    u8 shape;
    u8 bg_delay;
    u8 done;
    u8 unknown_18F;
    void *child;
    void *script;
    void *overlay;
    void *sprite;
    u8 unknown_1A0[4];
    void *effect;
    void *windows[2];
    void *record;
    void *argument;
    InterpolationState scroll;
    InterpolationState scroll_y;
    InterpolationState sprite_y;
    InterpolationState radius;
} State;

typedef u32 (*TaskCallback)(void *task, void *request, void *payload);

extern const u8 data_08504B98[];
extern const u8 data_083A2E08[];
extern const u8 data_083A2E10[];
extern const u8 data_083A2E18[];
extern const u8 data_083A2E20[];
extern const u8 data_0894DB94[];
extern const u8 data_0894D97C[];
extern const u8 data_088F5D1C[];
extern const u8 data_0894D79C[];
extern const WindowShape *const data_083A2DDC[];
extern const u8 data_083A2DC4[];
extern const u8 data_0894B9DC[];
extern const u8 data_088F46CC[];
extern u16 data_03003860[];
extern u8 data_03003862[];
extern u8 data_06008000[];
extern u8 data_06007000[];

extern u32 func_0810EC04(void *task, void *request, void *payload);
extern void *func_08005B6C(TaskCallback callback, u16 payload_size,
                           void *descriptor, void *parent);
extern void func_0801CAE0(s16 *out);
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void *func_080D3904(void);
extern void func_080E0608(InterpolationState *, s16, s16, s16);
extern void func_080E064C(InterpolationState *);
extern u8 func_080E0690(InterpolationState *);
extern void func_080D74E0(u8, u8, u8, s16, s16, void *, void *);
extern u16 func_080035A8(u8);
extern u16 func_080035D0(u8);
extern void func_08003508(s16, u8);
extern void func_08003558(s16, u8);
extern void *func_080D5CC0(const void *, u16, s16, s16, u16, u8, u8, u32);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void func_080107D4(void *, s16, s16, u8);
extern void *func_080E051C(void *);
extern void *func_080DAB84(u8, u8, u8, void *);
extern void *func_080D3E9C(const void *, void *);
extern void func_080DAC40(void *, s16, s16, u16);
extern void func_080D9B98(void *);
extern void func_080DADFC(void *);
extern void func_080D3FF8(void *, u8);
extern void *func_080D3F08(void *);
extern void *func_080D9B64(void *);
extern void *func_080DAD94(s16, s16, u8, void *);
extern void func_080DADE8(void *, u8);
extern void *func_080DAE44(void *);
extern void func_080D72C8(const void *, u8, u8, s16, s16, u16, u8);
extern void *func_080DABB4(void *task);
extern void func_080D7468(const void *, u8, s16, s16);
extern void *func_080D6098(s16, s16, u16, u8, u16, void *, const void *, void *);
extern void *func_080D4704(const void *, void *);
extern void *func_080D4774(void *);
extern void *func_080D6134(void *);
extern void func_08011428(void *);

/* Steps the BG2 layer of data_088F5D1C one pixel left and down whenever the
 * delay runs out.  The ROM repeats this block in phases 0x109-0x10C
 * (0x0810F760, 0x0810F89A, 0x0810F938, 0x0810F9CC), each copy computing the
 * three field addresses before the test. */
static inline void scroll_background(s16 *x, s16 *y, u8 *delay)
{
    if (--*delay == 0) {
        *delay = 1;
        (*x)--;
        (*y)++;
        func_080D7468(data_088F5D1C, 2, *x, *y);
    }
}

/* Loads row table `index` into the window's rows from scanline 32.  The ROM
 * repeats it in phases 0x108 and 0x109 (0x0810F6A2, 0x0810F816), each copy
 * reading the window once and passing that value to both calls
 * (sp+0x54 at 0x0810F6AE/0x0810F6FC, sl at 0x0810F820/0x0810F86E). */
static inline void set_window_shape(void *window, u8 index)
{
    const WindowShape *shape;
    WindowLine *lines;
    u16 i;

    shape = data_083A2DDC[index];
    lines = func_080DABB4(window);
    for (i = 0; i < shape->count; i++) {
        lines[i + 32].left = shape->rows[i].left;
        lines[i + 32].right = shape->rows[i].right;
    }
    func_080D9B98(window);
}

u32 func_0810EF0C(void *owner, Request *request, State *s)
{
    MapBounds bounds;
    Descriptor descriptor;

    switch (request->phase) {
    case 0:
        s->argument = request->argument;
        func_0801CAE0(bounds.values);
        s->x = (bounds.rect.left + (bounds.rect.width >> 1)) >> 2;
        s->y = (bounds.rect.top + (bounds.rect.height >> 1)) >> 2;
        break;
    case 1:
        break;
    case 0x100:
        descriptor.done = &s->done;
        s->child = func_08005B6C(func_0810EC04, 0x2F8, &descriptor, owner);
        func_0814186C(data_03003862, s->palette, 0x5F);
        func_0814186C(func_080D3904(), data_03003862, 0x5F);
        s->timer = 0x21;
        request->phase++;
        break;
    case 0x101:
        if (--s->timer != 0)
            break;
        func_080E0608(&s->scroll, 0xE0, 0x50, 0x50);
        func_080D74E0(1, 2, 2, s->x - 0x78, s->y - s->scroll.current,
                      data_06008000, data_06007000);
        g_control_flags_03000940.display |= func_080035A8(1);
        s->timer = 0x14;
        request->phase++;
        break;
    case 0x102:
        if (!func_080E0690(&s->scroll)) {
            func_080E064C(&s->scroll);
            func_08003558(s->y - s->scroll.current, 1);
            break;
        }
        if (s->done == 0)
            break;
        if (s->timer != 0) {
            if (--s->timer != 0)
                break;
        }
        func_080E0608(&s->scroll, 0x78, 0x38, 0x38);
        func_080E0608(&s->scroll_y, 0x50, 0x70, 0x38);
        func_080E0608(&s->sprite_y, -0x20, 0x46, 0x38);
        s->sprite = func_080D5CC0(data_08504B98, 0, 0xBA, s->sprite_y.current,
                                  0x38C, 6, 2, 0);
        s->record = func_080DFD8C(data_083A2E08, 1, 4, 0, owner);
        s->done = 2;
        request->phase++;
        break;
    case 0x103:
        func_080E064C(&s->scroll);
        func_080E064C(&s->scroll_y);
        func_080E064C(&s->sprite_y);
        func_08003508(s->x - s->scroll.current, 1);
        func_08003558(s->y - s->scroll_y.current, 1);
        func_080107D4(s->sprite, 0xBA, s->sprite_y.current, 0);
        if (!func_080E0690(&s->scroll))
            break;
        if (!func_080E0690(&s->scroll_y))
            break;
        if (!func_080E0690(&s->sprite_y))
            break;
        s->timer = 1;
        request->phase++;
        break;
    case 0x104: {
        /* As src/0811B888.c's `bar`: the second window is stored at
         * [r6, #4] off the first one's address (0x0810F25C, 0x0810F27C). */
        void **windows;

        s->child = func_080E051C(s->child);
        if (s->child != 0)
            break;
        if (--s->timer != 0)
            break;
        windows = s->windows;
        windows[0] = func_080DAB84(1, 0, 0, owner);
        windows[1] = func_080DAB84(0, 0, 0, owner);
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 0xA0;
        g_control_flags_03000940.win1h_hi = 0;
        g_control_flags_03000940.win1h_lo = 0;
        g_control_flags_03000940.win1v_hi = 0;
        g_control_flags_03000940.win1v_lo = 0xA0;
        g_control_flags_03000940.winin_lo = 0x3F;
        g_control_flags_03000940.winin_hi = 0x3F & ~func_080035D0(3);
        g_control_flags_03000940.winout_lo =
            0x3F & ~(func_080035D0(2) | func_080035D0(3) | 0x20);
        g_control_flags_03000940.display |= 0x6000;
        s->script = func_080D3E9C(data_0894DB94, owner);
        func_080DAC40(windows[0], 0x82, 0x30, s->radius.current);
        func_080D9B98(windows[0]);
        s->timer = 0x1E;
        func_080E0608(&s->radius, 0xD2, 0xA, 0x25);
        request->phase++;
        break;
    }
    case 0x105:
        if (s->timer != 0) {
            if (--s->timer != 0)
                break;
            s->record = func_080DFD8C(data_083A2E10, 1, 4, 0, owner);
        }
        func_080E064C(&s->radius);
        func_080DADFC(s->windows[0]);
        func_080DAC40(s->windows[0], 0x82, 0x30, s->radius.current);
        func_080D9B98(s->windows[0]);
        if (!func_080E0690(&s->radius))
            break;
        func_080D3FF8(s->script, 1);
        s->record = func_080DFD8C(data_083A2E18, 1, 4, 0x32, owner);
        s->timer = 0x3C;
        s->x_phase = 0xB;
        s->y_phase = 0xD;
        func_080E0608(&s->radius, 0xA, 3, 0x1E);
        g_control_flags_03000940.bldy_lo = 0xC;
        request->phase++;
        break;
    case 0x106: {
        u8 size;
        u8 phase;
        s16 x;
        s16 y;

        if (s->timer <= 0x1E)
            func_080E064C(&s->radius);
        size = s->radius.current;
        if (s->timer & 2)
            size -= 3;
        s->x_phase--;
        s->y_phase--;
        /* The ROM reloads each phase after the stores above and before the
         * default position (0x0810F438 then 0x0810F43A; 0x0810F45C then
         * 0x0810F45E). */
        phase = s->x_phase;
        x = 0x82;
        if (phase == 1)
            x = 0x83;
        else if (phase == 3)
            x = 0x81;
        else if (phase == 6)
            x = 0x84;
        else if (phase == 9)
            x = 0x80;
        phase = s->y_phase;
        y = 0x30;
        if (phase == 0)
            y = 0x2F;
        else if (phase == 2)
            y = 0x31;
        else if (phase == 5)
            y = 0x32;
        else if (phase == 8)
            y = 0x2E;
        if (s->x_phase == 0)
            s->x_phase = 0xB;
        if (s->y_phase == 0)
            s->y_phase = 0xD;
        func_080DADFC(s->windows[0]);
        func_080DAC40(s->windows[0], x, y, size);
        func_080D9B98(s->windows[0]);
        if (--s->timer != 0)
            break;
        func_080D3FF8(s->script, 0);
        func_080E0608(&s->radius, 3, 0, 3);
        request->phase++;
        break;
    }
    case 0x107:
        func_080E064C(&s->radius);
        func_080DADFC(s->windows[0]);
        func_080DAC40(s->windows[0], 0x82, 0x30, s->radius.current);
        func_080D9B98(s->windows[0]);
        if (!func_080E0690(&s->radius))
            break;
        s->script = func_080D3F08(s->script);
        if (s->script != 0)
            break;
        s->windows[0] = func_080D9B64(s->windows[0]);
        if (s->windows[0] != 0)
            break;
        s->windows[1] = func_080D9B64(s->windows[1]);
        if (s->windows[1] != 0)
            break;
        s->windows[0] = func_080DAD94(0x82, 0x30, 1, owner);
        func_080DADE8(s->windows[0], 1);
        s->script = func_080D3E9C(data_0894D97C, owner);
        s->timer = 0x1C;
        request->phase++;
        break;
    case 0x108: {
        /* As in phase 0x104: the second window goes to [sb, #4]
         * (0x0810F5C6, 0x0810F5F8). */
        void **windows;

        if (s->timer != 0) {
            if (--s->timer == 0) {
                g_control_flags_03000940.display &= 0x9FFF;
                g_control_flags_03000940.bldcnt_lo = 0;
            }
        }
        s->script = func_080D3F08(s->script);
        if (s->script != 0)
            break;
        s->windows[0] = func_080DAE44(s->windows[0]);
        if (s->windows[0] != 0)
            break;
        windows = s->windows;
        windows[0] = func_080DAB84(1, 0, 0, owner);
        windows[1] = func_080DAB84(0, 0, 0, owner);
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 0xA0;
        g_control_flags_03000940.win1h_hi = 0;
        g_control_flags_03000940.win1h_lo = 0;
        g_control_flags_03000940.win1v_hi = 0;
        g_control_flags_03000940.win1v_lo = 0xA0;
        g_control_flags_03000940.winin_lo = 0x3F;
        g_control_flags_03000940.winin_hi = 0x3F & ~func_080035D0(3);
        g_control_flags_03000940.winout_lo =
            0x3F & ~(func_080035D0(2) | func_080035D0(3) | 0x20);
        g_control_flags_03000940.display |= 0x6000;
        func_080D72C8(data_088F5D1C, 0, 2, 0, 0, 0, 1);
        s->script = func_080D3E9C(data_0894D79C, owner);
        set_window_shape(windows[0], s->shape);
        s->record = func_080DFD8C(data_083A2E20, 1, 4, 0, owner);
        s->timer = 3;
        s->bg_delay = 1;
        s->x_phase = 0;
        request->phase++;
        break;
    }
    case 0x109: {
        u16 offsets[5] = {4, 2, 1, 0, 1};
        u16 x, y, z;

        scroll_background(&s->bg_x, &s->bg_y, &s->bg_delay);
        if (s->x_phase < 5) {
            func_08011040(s->sprite, &x, &y, &z);
            x += offsets[s->x_phase];
            y -= offsets[s->x_phase];
            func_080107D4(s->sprite, x, y, 0);
            s->x_phase++;
        }
        if (--s->timer != 0)
            break;
        if (++s->shape < 6) {
            set_window_shape(s->windows[0], s->shape);
            s->timer = 3;
            break;
        }
        s->timer = 0xC;
        request->phase++;
        break;
    }
    case 0x10A:
        scroll_background(&s->bg_x, &s->bg_y, &s->bg_delay);
        if (--s->timer != 0)
            break;
        s->effect = func_080D6098(0x40, 0x70, 0, 1, 1, s->unknown_1A0,
                                  data_083A2DC4, owner);
        s->overlay = func_080D4704(data_0894B9DC, owner);
        s->timer = 0x3C;
        request->phase++;
        break;
    case 0x10B:
        scroll_background(&s->bg_x, &s->bg_y, &s->bg_delay);
        if (--s->timer != 0)
            break;
        data_03003860[0x71] = 0x7FFF;
        func_080D72C8(data_088F46CC, 1, 3, 0, 0, 0, 0);
        func_080E0608(&s->radius, 0, 0xD2, 0x3C);
        request->phase++;
        break;
    case 0x10C:
        scroll_background(&s->bg_x, &s->bg_y, &s->bg_delay);
        func_080E064C(&s->radius);
        func_080DAC40(s->windows[1], 0x40, 0x70, s->radius.current);
        func_080D9B98(s->windows[1]);
        if (!func_080E0690(&s->radius))
            break;
        g_control_flags_03000940.display &= ~func_080035A8(2);
        g_control_flags_03000940.display &= 0x9FFF;
        request->phase++;
        break;
    case 0x10D:
        s->script = func_080D3F08(s->script);
        if (s->script != 0)
            break;
        s->overlay = func_080D4774(s->overlay);
        if (s->overlay != 0)
            break;
        s->effect = func_080D6134(s->effect);
        if (s->effect != 0)
            break;
        s->windows[0] = func_080D9B64(s->windows[0]);
        if (s->windows[0] != 0)
            break;
        s->windows[1] = func_080D9B64(s->windows[1]);
        if (s->windows[1] != 0)
            break;
        func_08011428(s->sprite);
        s->sprite = 0;
        func_0814186C(s->palette, data_03003862, 0x5F);
        request->phase = 2;
        break;
    }
    return 0;
}
