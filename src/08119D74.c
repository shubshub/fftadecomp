#include "ffta.h"
#include "control_flags.h"

/* One row of a window task's scanline payload (func_080DABB4), as
 * src/0811435C.c declares it.  volatile: the ROM loads each edge just before it
 * stores it and never uses the value (0x08119F5C, 0x08119F68, 0x08119FAA,
 * 0x08119FB6). */
typedef struct __attribute__((packed)) {
    volatile u8 right : 8;
    volatile u8 left : 8;
} WindowLine;

typedef struct InterpolationState {
    s16 current;
    s16 remaining;
    s16 error;
    s16 step;
    s16 period;
    s16 distance;
} InterpolationState;

/* A row count, then a left and right edge per row, as src/0810EF0C.c declares
 * it.  The ROM reads the count a byte at a time (0x08119F36, 0x08119F38). */
typedef struct __attribute__((packed)) {
    u16 count;
    struct __attribute__((packed)) {
        u8 left;
        u8 right;
    } rows[1];
} WindowShape;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *actor;
    u8 unknown_08[14];
    u16 mode;
} Event08119D74;

typedef struct {
    u8 mode;
    u8 count;
    u8 index;
    u8 timer;
    void *objects[5];
    void *banner;
    void *timeline;
    void *overlays[2];
    void *loading;
    void *actor;
    void *windows[2];
    InterpolationState motion;
    void *record_task;
} State08119D74;

typedef struct {
    u32 unknown_00;
    void *resource;
    u8 unknown_08[12];
    u16 flags;
    u16 unknown_16;
    u32 unknown_18;
} Request08119D74;

typedef u32 TaskCallback08119D74(void *, void *, void *);

extern const u8 data_083A64F4[];
extern const u8 data_088F16D0[];
extern const u8 data_088F65BC[];
extern const u8 data_0894DD24[];
extern const u8 data_0894C4D0[];
extern const u8 data_0894C4E4[];
extern const WindowShape data_0894E5B8;
extern const WindowShape data_0894E63C;
extern const u8 data_083A655C[];
extern TaskCallback08119D74 func_08119C88;
extern void *func_08005B6C(TaskCallback08119D74 *callback, u16 payload_size,
                           void *descriptor, void *parent);
extern void *func_080E03F8(void *, const void *, u8, u8, u32, void *);
extern void func_080D38B4(void);
extern void *func_080E05DC(void *);
extern u8 func_080D8924(void *object, u16 flags, u16 delay, void *parent);
extern u8 func_080D8858(void *, u16);
extern void func_080D49FC(u8, u8, u16, s16, s16);
extern void *func_080D4B64(u8, const void *, u16, u8);
extern void *func_080D4D2C(void *, u8);
extern u8 func_080D48DC(void **tasks, u16 count);
extern u16 func_080035A8(u8);
extern u16 func_080035D0(u8);
extern void func_080D7220(const void *, u8, u8, s16, s16, u16);
extern void *func_080D3E9C(const void *, void *);
extern void *func_080D3F08(void *);
extern void *func_080D4704(const void *, void *);
extern void *func_080DAB84(u8, u8, u8, void *);
extern WindowLine *func_080DABB4(void *);
extern void func_080D9B98(void *);
extern void *func_080D9B64(void *);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void func_080E0608(InterpolationState *, s16, s16, s16);
extern void func_080E064C(InterpolationState *);
extern void func_080D7468(const void *, u8, s16, s16);
extern u8 func_080E0570(void **objects, u16 count);
extern void *func_080DD4A4(void *, u8);

/* Complete [0x08119D74, 0x0811A1AC): 1080 bytes, 460 instructions. */
u32 func_08119D74(void *task, Event08119D74 *event, State08119D74 *s)
{
    Request08119D74 request;

    switch (event->phase) {
    case 0: {
        u8 kind;

        s->mode = event->mode;
        s->actor = event->actor;
        kind = 5;
        if (s->mode)
            kind = 0;
        s->loading = func_080E03F8(s->actor, data_083A64F4, kind, 1, 0, task);
        break;
    }
    case 1:
        func_080D38B4();
        break;
    case 0x100: {
        void **windows;
        const WindowShape *shape;
        WindowLine *lines;
        s16 x;
        s16 y;
        u16 i;

        s->loading = func_080E05DC(s->loading);
        if (s->loading)
            break;
        if (s->mode) {
            s->timer = 1;
            s->count = func_080D8924(s->actor, 0, 0x3C, task);
            if (s->count == 0)
                event->phase = 0x103;
            else
                event->phase = 0x102;
            break;
        }
        func_080D49FC(0, 2, 0, 0x78, 0x20);
        s->banner = func_080D4B64(0, data_088F16D0, 0x3EA, 7);
        g_control_flags_03000940.display |= func_080035A8(2);
        func_080D7220(data_088F65BC, 1, 3, 0, 0x20, 0);
        s->timeline = func_080D3E9C(data_0894DD24, task);
        s->overlays[0] = func_080D4704(data_0894C4D0, task);
        s->overlays[1] = func_080D4704(data_0894C4E4, task);
        windows = s->windows;
        windows[0] = func_080DAB84(1, 0, 0, task);
        windows[1] = func_080DAB84(0, 0, 0, task);
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 0xA0;
        g_control_flags_03000940.win1h_hi = 0;
        g_control_flags_03000940.win1h_lo = 0;
        g_control_flags_03000940.win1v_hi = 0;
        g_control_flags_03000940.win1v_lo = 0xA0;
        g_control_flags_03000940.winin_lo = 0x3F & ~func_080035D0(2);
        g_control_flags_03000940.winin_hi = 0x3F & ~func_080035D0(2);
        g_control_flags_03000940.winout_lo = 0x3F & ~func_080035D0(3);
        g_control_flags_03000940.display |= 0x6000;

        /* Copies one shape into each window's rows, from row 0x20 down.  The
         * ROM keeps the first shape's x in r6 (0x08119F48) and adds the second
         * one's as an immediate (0x08119FA8, 0x08119FB4). */
        x = 0x58;
        y = 0x20;
        shape = &data_0894E5B8;
        lines = func_080DABB4(windows[0]);
        for (i = 0; i < shape->count; i++) {
            WindowLine *line = &lines[i + y];
            s32 left, right;

            left = shape->rows[i].left + x;
            line->left = left;
            right = shape->rows[i].right + x;
            line->right = right;
        }
        shape = &data_0894E63C;
        lines = func_080DABB4(windows[1]);
        for (i = 0; i < shape->count; i++) {
            WindowLine *line = &lines[i + y];
            s32 left, right;

            left = shape->rows[i].left + 0x78;
            line->left = left;
            right = shape->rows[i].right + 0x78;
            line->right = right;
        }
        func_080D9B98(windows[0]);
        func_080D9B98(windows[1]);
        s->record_task = func_080DFD8C(data_083A655C, 1, 4, 0, task);
        func_080E0608(&s->motion, 0, 0x1E, 0x5A);
        s->index = 0x3C;
        event->phase++;
        break;
    }
    case 0x101:
        func_080E064C(&s->motion);
        func_080D7468(data_088F65BC, 3, -s->motion.current, 0x20);
        if (--s->index)
            break;
        s->count = func_080D8858(s->actor, 0);
        if (s->count == 0) {
            event->phase = 0x103;
            break;
        }
        s->timer = 1;
        event->phase++;
        break;
    case 0x102:
        func_080E064C(&s->motion);
        func_080D7468(data_088F65BC, 3, -s->motion.current, 0x20);
        func_080E0570(s->objects, 5);
        if (--s->timer)
            break;
        request.flags = s->index;
        request.resource = func_080DD4A4(s->actor, s->index);
        /* Nothing here keeps index below the five places of objects (str at
         * 0x0811A0D6).  The function is effect 0x14C, and only ability 0x151
         * names that effect.  The ability's area is one tile and its four
         * neighbours, and each tile gives at most one unit, so count should
         * be at most 5. */
        s->objects[s->index] = func_08005B6C(func_08119C88, 0x20, &request,
                                             task);
        s->timer = 0x28;
        s->index++;
        if (s->index == s->count)
            event->phase++;
        break;
    case 0x103:
        func_080E064C(&s->motion);
        func_080D7468(data_088F65BC, 3, -s->motion.current, 0x20);
        s->timeline = func_080D3F08(s->timeline);
        if (s->timeline)
            break;
        s->banner = func_080D4D2C(s->banner, 0);
        if (s->banner)
            break;
        if (!func_080D48DC(s->overlays, 2))
            break;
        g_control_flags_03000940.display &= ~func_080035A8(2);
        g_control_flags_03000940.display &= ~func_080035A8(3);
        g_control_flags_03000940.display &= 0x9FFF;
        s->windows[0] = func_080D9B64(s->windows[0]);
        if (s->windows[0])
            break;
        s->windows[1] = func_080D9B64(s->windows[1]);
        if (s->windows[1])
            break;
        if (func_080E0570(s->objects, 5))
            event->phase = 2;
        break;
    }
    return 0;
}
