#include "ffta.h"

/* 0x080DB8AC..0x080DB942: 150 complete bytes, including one literal word.
 * f0b587b0071c134e05ac6d460a350821785e0a22b95e0c23fa5e009502ab41f75bf802a8
 * 00881038208002a800881030a08028882038608028880830e080201c311c00220023fcf7
 * 87fe0006002803d000201ce0a05539086c460e3404ab0825785f0a22b95e0c257a5f0094
 * 019303ab40f7fcff03a800887838000400142188603909040914fdf7f9f80006000e07b0
 * f0bc02bc0847
 */

typedef struct {
    u8 unknown_00[8];
    s16 x;
    s16 y;
    s16 z;
} PositionState;

typedef struct {
    s16 left, top, right, bottom;
} Rect080DB8AC;

extern const s16 g_object_083955A0[];
extern void func_0801C984(s16 x, s16 y, s16 z, s16 *screen_x,
                          s16 *screen_y);
extern void func_0801C918(s16 x, s16 y, s16 z, s16 *screen_x,
                          s16 *screen_y, s16 *depth);
extern u8 func_080D8604(Rect080DB8AC *, const s16 *, u8, const s16 *);
extern int func_080D8B28(s16 x, s16 y);

/* An inlined copy of func_080DC014 (src/080DC014.c).  Its frame block lies at
 * sp+0xC..0x11, and the ROM re-derives &projected[0] from sp at the call and
 * after it (0x080DB91A, 0x080DB920). */
static inline u8 ProjectedTest(const PositionState *state)
{
    s16 projected[3];
    s16 *screen_y = &projected[1];
    s16 *depth = &projected[2];

    func_0801C918(state->x, state->y, state->z, &projected[0], screen_y, depth);
    return func_080D8B28((s16)(projected[0] - 120), (s16)(*screen_y - 96));
}

/* An inlined copy of func_080DBF4C (src/080DBF4C.c).  Here the rectangle is a
 * local of the caller, so screen_x is read again after the first store
 * (0x080DB8CE, 0x080DB8D6). */
static inline void ScreenRect(const PositionState *position,
                              Rect080DB8AC *rectangle)
{
    s16 screen_x;
    s16 screen_y;
    s16 *horizontal = &screen_x;
    s16 *vertical = &screen_y;

    func_0801C984(position->x, position->y, position->z, horizontal, vertical);
    rectangle->left = screen_x - 16;
    rectangle->right = screen_x + 16;
    rectangle->top = *vertical - 32;
    rectangle->bottom = *vertical + 8;
}

/* What func_080DBF90 (src/080DBF90.c) does: project the position, build the
 * rectangle around it and test it against area with mode and adjustment.
 * Inlined, its area argument is loaded at entry (0x080DB8B2) and kept in r6
 * across the projection; the rectangle is the ScreenRect copy above. */
static inline u8 RectTest(const PositionState *position, const s16 *area,
                          u8 mode, const s16 *adjustment)
{
    Rect080DB8AC bounds;

    ScreenRect(position, &bounds);
    return func_080D8604(&bounds, area, mode, adjustment);
}

u8 func_080DB8AC(const PositionState *state)
{
    if (RectTest(state, g_object_083955A0, 0, 0) == 0)
        return ProjectedTest(state);
    return 0;
}
