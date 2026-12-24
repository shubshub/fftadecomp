#include "ffta.h"

/* Complete target [0x0809FDC0, 0x0809FEEE): 302 bytes.
 * f0b586b0071c02ad69460a31281c7ef78ffc0021785e0222b95e0423fa5e04ac6b461233
 * 009305ab0193231c7cf794fd78892188401820806088b989401860800022a15e02a80023
 * c05e0e1a0220215e0222a85e0d1a3004001429040914a1f01ffd0004040e002e00da7642
 * 002d00da6d42ae4200db351c201c67f711fe0004001468430612201c67f700fe00040014
 * 68430512002e03d1002d1dd1002042e00823f95e301ca2f027fc002811d1301c002e00da
 * 70420e217c5ea0420add311c002e00da7142301ca2f016fc061c664300e0061c002d19d0
 * 0822b95e281ca2f00bfc002811d1281c002d00da68420e23fc5ea0420add291c002d00da
 * 6942281ca2f0fafb051c654300e0051c02a8008880190004001402a949884919090409
 * 147ef77efb012006b0f0bc02bc0847
 *
 * Moves the camera one step towards the screen position of a point plus an
 * offset, and returns 0 when no distance is left.  Each axis moves by its
 * distance divided by value_08.  Where that is 0, it moves by value_0E, or
 * by the distance itself if that is no larger. */

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u16 unknown_06;
} Position0809FDC0;

/* The request at data_0200F898 (src/080A83A4.c, src/080A1A14.c).  value_08
 * and value_0E are read with ldrsh (0x0809FE62, 0x0809FE78). */
typedef struct {
    Position0809FDC0 position;
    s16 value_08;
    u16 value_0A;
    u16 value_0C;
    s16 value_0E;
} RequestState;

extern void func_0801E6F0(s16 *x, s16 *y);
extern void func_0801C918(s16 x, s16 y, s16 z, s16 *screen_x, s16 *screen_y,
                          s16 *screen_z);
extern u16 func_08141860(s16 horizontal, s16 vertical);
extern s16 func_08007A60(u8 index);
extern s32 func_08007A4C(u8 index);
extern void func_0801E5E0(s16 x, s16 y);

#define ABS(value) ((value) < 0 ? -(value) : (value))

u32 func_0809FDC0(RequestState *state)
{
    Position0809FDC0 camera;
    Position0809FDC0 screen;
    s32 dx;
    s32 dy;
    s32 distance;
    s32 angle;
    s32 step;

    func_0801E6F0(&camera.x, &camera.y);
    func_0801C918(state->position.x, state->position.y, state->position.z,
                  &screen.x, &screen.y, &screen.z);
    screen.x += state->value_0A;
    screen.y += state->value_0C;
    dx = screen.x - camera.x;
    dy = screen.y - camera.y;
    angle = func_08141860(dx, dy) >> 8;
    if (dx < 0)
        dx = -dx;
    if (dy < 0)
        dy = -dy;
    if (dx >= dy)
        distance = dx;
    else
        distance = dy;
    dx = func_08007A60(angle) * distance >> 8;
    dy = (s16)func_08007A4C(angle) * distance >> 8;
    if (dx == 0 && dy == 0)
        return 0;
    if (dx != 0) {
        step = dx / state->value_08;
        if (step == 0) {
            if (ABS(dx) > state->value_0E)
                dx = dx / ABS(dx) * state->value_0E;
        } else {
            dx = step;
        }
    }
    if (dy != 0) {
        step = dy / state->value_08;
        if (step == 0) {
            if (ABS(dy) > state->value_0E)
                dy = dy / ABS(dy) * state->value_0E;
        } else {
            dy = step;
        }
    }
    func_0801E5E0(camera.x + dx, camera.y + dy);
    return 1;
}
