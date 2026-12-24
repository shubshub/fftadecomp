/* Complete target [0x080F29B4, 0x080F2CDC): 808 bytes, 360 instructions,
 * including the literal pools.
 * Target bytes:
 * f0b557464e464546e0b486b08146059190460e8880204000864218d0864202dc
 * 002e0bd073e10448864200d1bee00130864200d10be16ae10101000005994868
 * 4246d06278201080382050805fe143460021585e0222995e0322009242460c32
 * 01924c4a02924b46039300220123e3f739fb4146886148480025009501210191
 * 002102220023e4f7b7fc0020002100224b46e8f79df88246404f391c42310878
 * 3f243f200870022010f7b8fd8443381c443001780470391c3b3108780d700139
 * 08780d70053108780d7001390878ff200870398880229201101c084338805346
 * 404643626c200090019602960395494604910220a0218901d02292017823e6f7
 * 85ff051ce6f7acff8446254c0023217860780002084347463437464640368342
 * 16d29900c918890061448c22d2008918580020188278c078000210438881581c
 * 0004030c21786078000208438342e8d3281c0121e7f74ef8012010f787fd4346
 * 9d62381c002128221823edf773fd301c002134221823edf76dfd0a484946e1f7
 * b3f94146c86108484946e1f7e1fd4246106257e038a83908d4588f0840090003
 * 0cea94089cd6940880b594084146886a062242449146082343449a4647463437
 * 46464036002824d0e6f74aff051c4146c8880004801404020889000440140302
 * 002290008018800040198c21c90040180460110259184160501c0004020c672a
 * efd94a461088013810805346188801381880381cedf740fd301cedf73dfd4146
 * 486a8b8e3188009178216c22e7f716ff4246506ae6f7d6ff381cedf74ffd0006
 * 002864d0059b1888013018805fe04146886a4646063647460837002822d0e6f7
 * fffe051c4246d088000480140402108900044014030200229000801880004019
 * 8c21c90040180460110259184160501c0004020c672aefd93088013830803888
 * 013838804246106ae1f78afd4346186200282cd1d869e1f74df94146c8610028
 * 25d18869e3f75cfa4246906100281ed1506ae6f76dff43465862002817d1986a
 * e6f766ff41468862002810d1022010f781fc0b4c218881432180002010f7b6fc
 * 21880848084020800220059a1080002006b038bc9846a146aa46f0bc02bc0847
 * 40090003ffdf0000
 */
#include "ffta.h"
#include "control_flags.h"

typedef struct {
    u16 state;
    u16 unknown_02;
    void *unknown_04;
} Event080F29B4;

typedef struct {
    s16 current;
    s16 remaining;
    s16 error;
    s16 step;
    s16 period;
    s16 distance;
} Interpolation080F29B4;

typedef struct {
    s32 x;
    s32 y;
    u8 unknown_08[4];
    u16 unknown_0C;
    u8 unknown_0E[6];
} Line080F29B4;

typedef struct __attribute__((packed)) {
    u16 count;
    u16 values[1];
} LineTable080F29B4;

typedef struct {
    s16 x;
    s16 y;
    u8 unknown_04[2];
    s16 scroll_x;
    s16 scroll_y;
    u8 unknown_0A[2];
    void *outputs[3];
    void *particle;
    void *sequence;
    void *animation;
    void *window;
    void *lines;
    void *unknown_2C;
    u8 unknown_30[4];
    Interpolation080F29B4 width;
    Interpolation080F29B4 height;
} State080F29B4;

extern const u8 data_0839A838[];
extern const u8 data_088F58D4[];
extern const LineTable080F29B4 data_0894EA0C;
extern const u8 data_0894D69C[];
extern const u8 data_0894B580[];

extern void *func_080D6098(s16 x, s16 y, u16 depth, u8 mode, u16 count,
                           void **outputs, const void *entries, void *parent);
extern void func_080D73AC(const void *position, u8 bank, u8 layer, s16 x,
                          s16 y, u8 wrap);
extern void *func_080DAB84(u8 first, u8 second, u8 third, void *parent);
extern u16 func_080035D0(u8 index);
extern u16 func_080035A8(u8 index);
extern void *func_080D99C0(u8 channel, u32 first, u32 second, u16 value0,
                           u16 value1, u16 value2, u16 value3, u16 value4,
                           void *parent);
extern Line080F29B4 *func_080D9A14(void *task);
extern void func_080D9BA8(void *task, u8 enabled);
extern void func_08003620(u8 value);
extern void func_080E0608(Interpolation080F29B4 *state, s16 start, s16 end,
                          s16 duration);
extern void func_080E064C(Interpolation080F29B4 *state);
extern u8 func_080E0690(Interpolation080F29B4 *state);
extern void *func_080D3E9C(const void *sequence, void *parent);
extern void *func_080D4704(const void *value, void *parent);
extern void func_080DAA10(void *task, u16 x, u16 y, u16 width, u16 height);
extern void func_080D9B98(void *task);
extern void *func_080D4774(void *task);
extern void *func_080D3F08(void *object);
extern void *func_080D6134(void *task);
extern void *func_080D9B64(void *task);

/* The steps of advance_scanlines in src/080F9524.c, for scanlines 56 to 159
 * and with i << 8 in place of its offset table.  The ROM has this body twice,
 * at 0x080F2B60-0x080F2BC4 (phase 0x101) and 0x080F2C02-0x080F2C56 (phase
 * 0x102), each forming the task, &scroll_x and &scroll_y before the test. */
static inline void scroll_lines(void *task, s16 *x, s16 *y)
{
    if (task) {
        Line080F29B4 *lines = func_080D9A14(task);
        s32 line_x = (*x >> 2) << 8;
        s32 line_y = (*y >> 1) << 8;
        u16 i;

        for (i = 0; i < 104; i++) {
            lines[i + 56].x = line_x;
            lines[i + 56].y = line_y + (i << 8);
        }
        (*x)--;
        (*y)--;
    }
}

/* The steps of create_scanlines in src/080F9524.c: the line task for a
 * window that reaches 40 pixels left and right of (120, 108) and 52 above and
 * below it, its per-line parameters from the table, then the task is enabled
 * and BG mode 1 selected. */
static inline void *open_lines(void *owner)
{
    void *task = func_080D99C0(2, 40 << 8, 52 << 8, 120, 108, 0x100, 0x100,
                               0, owner);
    Line080F29B4 *lines = func_080D9A14(task);
    const LineTable080F29B4 *table = &data_0894EA0C;
    u16 i;

    for (i = 0; i < table->count; i++)
        lines[i + 56].unknown_0C = table->values[i];
    func_080D9BA8(task, 1);
    func_08003620(1);
    return task;
}

/* Draws the window's four sides around (120, 108); width and height are half
 * its size (src/080DAA10.c).  They have the type of Interpolation080F29B4's
 * `current`. */
static inline void draw_window(State080F29B4 *s, s16 width, s16 height)
{
    func_080DAA10(s->window, 120, 108, width, height);
    func_080D9B98(s->window);
}

u32 func_080F29B4(void *owner, Event080F29B4 *event, State080F29B4 *s)
{
    switch (event->state) {
    case 0:
        s->unknown_2C = event->unknown_04;
        s->x = 120;
        s->y = 56;
        break;
    case 0x100: {
        void *window;

        s->particle = func_080D6098(s->x, s->y, 0, 1, 3, s->outputs,
                                    data_0839A838, owner);
        func_080D73AC(data_088F58D4, 0, 2, 0, 0, 1);
        window = func_080DAB84(0, 0, 0, owner);
        g_control_flags_03000940.winin_lo = 0x3F;
        g_control_flags_03000940.winout_lo = 0x3F & ~func_080035D0(2);
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 255;
        g_control_flags_03000940.display |= 0x2000;
        s->window = window;
        s->lines = open_lines(owner);
        func_080E0608(&s->width, 0, 40, 24);
        func_080E0608(&s->height, 0, 52, 24);
        s->sequence = func_080D3E9C(data_0894D69C, owner);
        s->animation = func_080D4704(data_0894B580, owner);
        event->state++;
        break;
    }
    case 0x101:
        scroll_lines(s->lines, &s->scroll_x, &s->scroll_y);
        func_080E064C(&s->width);
        func_080E064C(&s->height);
        draw_window(s, s->width.current, s->height.current);
        if (func_080E0690(&s->width))
            event->state++;
        break;
    case 0x102:
        scroll_lines(s->lines, &s->scroll_x, &s->scroll_y);
        if ((s->animation = func_080D4774(s->animation)))
            break;
        if ((s->sequence = func_080D3F08(s->sequence)))
            break;
        if ((s->particle = func_080D6134(s->particle)))
            break;
        if ((s->window = func_080D9B64(s->window)))
            break;
        if ((s->lines = func_080D9B64(s->lines)))
            break;
        g_control_flags_03000940.display &= ~func_080035A8(2);
        func_08003620(0);
        g_control_flags_03000940.display &= ~0x2000;
        event->state = 2;
        break;
    }
    return 0;
}
