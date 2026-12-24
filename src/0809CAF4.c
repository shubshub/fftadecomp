#include "ffta.h"

/* Complete target [0x0809CAF4, 0x0809CC3C): 328 bytes, 152 instructions,
 * including three literal words (all 0x0200F740).
 * f0b584b01e4c226a0821505e0a23d15e0c23d25e6d460a35009503ab019302ab7ff700ff
 * 02aa111c208d098840181080628d288812182a8002a80021405e000260600023e85e0002
 * a06002a801882088091a09046088121a1204100c0f0c09140d1c002900da4d4200040314
 * 1c1c021c002b00da5c42a54204dd081c03e0000040f70002181c002800da40420004000c
 * 00040514012d09dc03482c300278fe2111400170002049e040f70002254c261c2c363178
 * 01200840002813d1380400161116a4f053fe0004000e60610021605e0002e0600223e05e
 * 000220613178012008433070e068001220802069001260802802616aa5f066fde061ff28
 * 02dc80204000e061072d0adc6421281c4843002800da0730c010081aa061092801dc0a20
 * a061084c201d6af759ffe0680002216909020014091481f7d9fc012004b0f0bc02bc0847
 * 40f70002
 */

typedef struct {
    u8 unknown_00[8];
    s16 x;
    s16 y;
    s16 z;
} Target0809CAF4;

/* The motion that func_08007AD0 (src/08007AD0.c) steps. */
typedef struct {
    s32 target_x;
    s32 target_y;
    s32 current_x;
    s32 current_y;
    s32 angle;
    s32 turn_percent;
    s32 speed;
} Motion0809CAF4;

/* The view's follow state.  func_0809D7E4 (src/0809D7E4.c) clears all 0x30
 * bytes, then sets x and y to the view's position and fills target, divisor
 * and the two offsets. */
typedef struct {
    s16 x;
    s16 y;
    Motion0809CAF4 motion;
    Target0809CAF4 *target;
    s32 divisor;
    s16 offset_x;
    s16 offset_y;
    u8 flags;
    u8 unknown_2D[3];
} Follow0809CAF4;

extern Follow0809CAF4 data_0200F740;

extern void func_0801C918(s16 x, s16 y, s16 z, s16 *screen_x, s16 *screen_y,
                          s16 *depth);
extern u16 func_08141860(s16 horizontal, s16 vertical);
extern void func_08007AD0(Motion0809CAF4 *motion);
extern void func_0801E5E0(s16 x, s16 y);

#define ABS(value) ((value) < 0 ? -(value) : (value))

/* Steps the motion and moves the view to it, the statements that end
 * func_08092390 (src/08092390.c) and func_08128708 (src/08128708.c).  The ROM
 * loads the state's address again for them (0x0809CC16), although r4 still
 * holds it (0x0809CBA0-0x0809CC14), and passes the motion as that pointer
 * plus 4 (0x0809CC18). */
static inline void step_view(Follow0809CAF4 *follow)
{
    s16 x;
    s16 y;

    func_08007AD0(&follow->motion);
    x = follow->motion.current_x >> 8;
    y = follow->motion.current_y >> 8;
    func_0801E5E0(x, y);
}

/* Moves the view one step towards the followed object; returns 0 once it is
 * within one pixel. */
s32 func_0809CAF4(void)
{
    s16 x;
    s16 y;
    s16 depth;
    s16 dx;
    s16 dy;
    s16 distance;

    func_0801C918(data_0200F740.target->x, data_0200F740.target->y,
                  data_0200F740.target->z, &x, &y, &depth);
    x += data_0200F740.offset_x;
    y += data_0200F740.offset_y;
    data_0200F740.motion.target_x = x << 8;
    data_0200F740.motion.target_y = y << 8;

    dx = x - data_0200F740.x;
    dy = y - data_0200F740.y;
    if (ABS(dx) > ABS(dy))
        distance = ABS(dx);
    else
        distance = ABS(dy);
    if (distance <= 1) {
        data_0200F740.flags &= ~1;
        return 0;
    }

    if (!(data_0200F740.flags & 1)) {
        /* BUG: dx and dy are whole pixels, but they are shifted right by 8
         * (0x0809CBB0-0x0809CBB4) like the 8.8 differences func_08007AD0
         * takes.  Within 256 pixels only their signs are left, 0 or -1, so the
         * first heading is 0, 0x80, 0xA0 or 0xC0 whatever the real direction.
         * func_08007AD0 then corrects it by only turn_percent (10 from 8
         * pixels on) a step: a view that has to move down starts to the right
         * and curves back.  See docs/bugs/0809CAF4/. */
#ifdef BUGFIX
        data_0200F740.motion.angle = func_08141860(dx, dy) >> 8;
#else
        data_0200F740.motion.angle = func_08141860(dx >> 8, dy >> 8) >> 8;
#endif
        data_0200F740.motion.current_x = data_0200F740.x << 8;
        data_0200F740.motion.current_y = data_0200F740.y << 8;
        data_0200F740.flags |= 1;
    }
    data_0200F740.x = data_0200F740.motion.current_x >> 8;
    data_0200F740.y = data_0200F740.motion.current_y >> 8;

    data_0200F740.motion.speed = (distance << 8) / data_0200F740.divisor;
    if (data_0200F740.motion.speed <= 0xFF)
        data_0200F740.motion.speed = 0x100;
    if (distance < 8) {
        data_0200F740.motion.turn_percent = 100 - distance * 100 / 8;
        if (data_0200F740.motion.turn_percent < 10)
            data_0200F740.motion.turn_percent = 10;
    } else {
        data_0200F740.motion.turn_percent = 10;
    }

    step_view(&data_0200F740);
    return 1;
}
