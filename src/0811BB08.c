// Target: complete [0x0811BB08, 0x0811BEC0), 952 bytes: 390 instructions
// and six literal pools (18 words).
#include "ffta.h"
#include "control_flags.h"

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    u8 unknown_08[12];
    u8 kind;
} Event;

typedef struct {
    s16 value;
    u16 unknown_02;
    int unknown_04;
    int unknown_08;
} Motion;

typedef struct {
    u16 timer;
    u8 index;
    u8 unknown_03;
    s16 x;
    s16 y;
    void *object;
    void *display;
    void *script;
    void *auxiliary;
    void *bar;
    void *child;
    void *startup;
    Motion first;
    Motion second;
    Motion third;
    void *record_task;
} State;

typedef struct {
    s16 x;
    s16 y;
} Point;

extern const u8 data_083A6B64[];
extern const u8 data_083A6B94[];
extern const u8 data_083A6BC4[];
extern const u8 data_083A6BC8[];
extern const u8 data_083A6BD4[];
extern const u8 data_088F1B34[];
extern const u8 data_088F65D4[];
extern const u8 data_088F6620[];
extern const u8 data_0894C850[];
extern const u8 data_0894DD98[];

extern void *func_080D7A70(const void *, u8, void *);
extern void func_080D35D8(void);
extern void *func_080D7ABC(void *);
extern void func_0801C960(s16, s16, s16 *, s16 *);
extern void func_080D72C8(const void *, u8, u8, s16, s16, u16, u8);
extern void func_080D49FC(u8, u8, u16, s16, s16);
extern void *func_080D4B64(u8, const void *, u16, u8);
extern void func_0800BDA4(void *, u8);
extern void func_0800BE10(void *, u32);
extern u16 func_080035A8(u8);
extern void *func_080D3E9C(const void *, void *);
extern void *func_080D4704(const void *, void *);
extern void *func_080DAB84(int, int, int, void *);
extern u16 func_080035D0(u8);
extern void func_080D9BA8(void *, u8);
extern void func_080E0608(Motion *, s16, s16, s16);
extern void *func_080D979C(u8, u8, u8, const void *, void *);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void func_080E064C(Motion *);
extern void func_080DAC40(void *, s16, s16, u16);
extern void func_0800BC08(u8, s16, s16);
extern u8 func_080E0690(Motion *);
extern void func_080DADFC(void *);
extern void *func_080D3F08(void *);
extern void *func_080D4774(void *);
extern void func_080D4D14(void *, u8);
extern void func_080D4020(void);
extern void func_080DBEB4(void *, u8);
extern void *func_080D9B64(void *);

u32 func_0811BB08(void *owner, Event *event, State *s)
{
    switch (event->phase) {
    case 0:
        /* The two table rows that hold this handler (0x08395368, 0x08395370)
         * are ids 0x174 and 0x175 through func_080D3818, and 0x173 and 0x174
         * through func_080D3508, so index is 0 or 1 except for id 0x173,
         * which gives 0xFF.  No call in this ROM passes 0x173; a malformed
         * turn record from a link partner could, and the three lookups in
         * phase 0x100 (0x0811BBBA, 0x0811BCEE, 0x0811BD12) would then read
         * past their arrays.  The report's stack-index premise
         * (config/stack_index_premises.json) excludes it. */
        s->index = event->kind - 0x74;
        s->object = event->object;
        if (s->index == 0)
            s->startup = func_080D7A70(data_083A6B64, 4, owner);
        else
            s->startup = func_080D7A70(data_083A6B94, 4, owner);
        break;
    case 1:
        func_080D35D8();
        break;
    case 0x100: {
        Point origins[2] = { { 0x150, 0x120 }, { 0xF0, 0xE0 } };
        s16 dx[2] = { 0, -16 };
        s16 dy[2] = { 44, 44 };

        s->startup = func_080D7ABC(s->startup);
        if (s->startup != 0)
            break;
        func_0801C960(origins[s->index].x, origins[s->index].y, &s->x, &s->y);
        if (s->index == 0)
            func_080D72C8(data_088F65D4, 0, 2, s->x, s->y, 0, 1);
        else
            func_080D72C8(data_088F6620, 0, 2, s->x, s->y, 0, 1);
        func_080D49FC(1, 3, 0, s->x, s->y + 12);
        s->display = func_080D4B64(1, data_088F1B34, 0x3F7, 7);
        func_0800BDA4(s->display, 1);
        if (s->index == 0)
            func_0800BE10(s->display, 1);
        g_control_flags_03000940.display |= func_080035A8(3);
        s->script = func_080D3E9C(data_0894DD98, owner);
        s->auxiliary = func_080D4704(data_0894C850, owner);
        s->bar = func_080DAB84(0, 0, 0, owner);
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 0xa0;
        g_control_flags_03000940.winin_lo = 0x3f;
        g_control_flags_03000940.winout_lo = 0x3f & ~func_080035D0(2);
        g_control_flags_03000940.display |= 0x2000;
        func_080D9BA8(s->bar, 1);
        func_080E0608(&s->first, 0, 0x5e, 0x28);
        s->timer = 0x3c;
        func_080E0608(&s->second, s->x, s->x + dx[s->index], 0x50);
        func_080E0608(&s->third, s->y + 12, s->y + dy[s->index] + 12, 0x50);
        s->child = func_080D979C(0, 2, 1, data_083A6BC4, owner);
        s->record_task = func_080DFD8C(data_083A6BD4, 1, 4, 0, owner);
        event->phase++;
        break;
    }
    case 0x101:
        func_080E064C(&s->first);
        func_080DAC40(s->bar, s->x, s->y, s->first.value);
        if (s->timer != 0 && --s->timer != 0)
            break;
        func_080E064C(&s->second);
        func_080E064C(&s->third);
        func_0800BC08(1, s->second.value, s->third.value);
        if (func_080E0690(&s->first) && func_080E0690(&s->second)
            && func_080E0690(&s->third)) {
            func_080E0608(&s->first, 0x5e, 0, 0x28);
            event->phase++;
        }
        break;
    case 0x102:
        func_080E064C(&s->first);
        func_080DADFC(s->bar);
        func_080DAC40(s->bar, s->x, s->y, s->first.value);
        if (!func_080E0690(&s->first))
            break;
        s->script = func_080D3F08(s->script);
        if (s->script != 0)
            break;
        s->auxiliary = func_080D4774(s->auxiliary);
        if (s->auxiliary != 0)
            break;
        func_080D4D14(s->display, 1);
        s->display = 0;
        g_control_flags_03000940.display &= ~func_080035A8(2);
        g_control_flags_03000940.display &= 0xdfff;
        func_080D4020();
        func_080DBEB4(s->object, 1);
        s->script = func_080D3E9C(data_083A6BC8, owner);
        event->phase++;
        break;
    case 0x103:
        s->bar = func_080D9B64(s->bar);
        if (s->bar != 0)
            break;
        s->child = func_080D9B64(s->child);
        if (s->child != 0)
            break;
        s->script = func_080D3F08(s->script);
        if (s->script != 0)
            break;
        g_control_flags_03000940.display &= ~func_080035A8(3);
        event->phase = 2;
        break;
    }
    return 0;
}
