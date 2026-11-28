/* Target: 0x08103510..0x081037B0 (672 bytes, 292 instructions), phase handler
 * for a moving sprite. */
#include "ffta.h"

/* The Position of func_080D6284's interface, as src/080D6284.c declares it.
 * The motion task it starts compares x and y as one word through xy
 * (src/080D5128.c: state->start.xy == state->end.xy). */
typedef union {
    struct { s16 x, y, z, unknown_06; } component;
    u32 xy;
} Position;

typedef struct {
    u16 phase;
    u16 unknown_02;
    s16 *start;
    s16 *end;
    u8 *status;
    u8 unknown_10[4];
    u16 mode;
} Descriptor;

typedef struct {
    u16 timer;
    u8 direction;
    u8 mode;
    u8 *status;
    void *sprite;
    void *effect;
    s16 x_curve[10];
    s16 y_curve[10];
    s16 x0, y0, x1, y1;
    void *task;
    void *animation;
} State;

extern const u8 data_08502A10[];
extern const u8 data_0839F2A4[];
extern const u8 data_0839F2B4[];
extern const u8 data_0839F294[];
extern const u8 data_084FF654[];
extern const u8 data_0839F26C[];

extern u16 func_08141860(s16 horizontal, s16 vertical);
extern void *func_080D5DD4(const void *header, u16 index, s16 x, s16 y,
                           u16 height, u8 mode, u8 palette);
extern void func_08011118(void *object, u8 value);
extern void func_08011120(void *object, u8 value);
extern void func_0801115C(void *object, u8 visible);
extern void func_08011014(void *object, u16 value);
extern void func_08011198(void *object);
extern void *func_08011484(void *object);
extern void func_08011428(void *object);
extern void *func_080D6284(void *object, Position *start, Position *end,
                           u16 delay, s16 *x_curve, s16 *y_curve,
                           s16 *z_curve, u16 flags, void *parent);
extern u8 func_080D63C8(void *task);
extern u8 func_080D6478(void *task);
extern void func_080D5C20(void *task);
extern void *func_080D6530(void *task);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);

int func_08103510(void *owner, Descriptor *d, State *s)
{
    Position start, end;
    u16 delay;
    u16 flags;
    s16 *point;
    s16 dx, dy;

    switch (d->phase) {
    case 0:
        point = d->start;
        s->x0 = point[0];
        s->y0 = point[1];
        point = d->end;
        s->x1 = point[0];
        s->y1 = point[1];
        s->status = d->status;
        s->mode = d->mode;
        *s->status = 0;
        break;
    case 0x100:
        dx = s->x1 - s->x0;
        dy = s->y1 - s->y0;
        s->direction = func_08141860(dx, dy) >> 12;
        s->sprite = func_080D5DD4(data_08502A10, 0, s->x0, s->y0, 0x393, 6, 0);
        func_08011118(s->sprite, data_0839F2A4[s->direction]);
        func_08011120(s->sprite, data_0839F2B4[s->direction]);
        func_0801115C(s->sprite, 0);
        d->phase++;
        break;
    case 0x101:
        start.component.x = s->x0;
        start.component.y = s->y0;
        start.component.z = 0;
        end.component.x = s->x1;
        end.component.y = s->y1;
        end.component.z = 0;
        delay = 10;
        if (s->mode == 0 || s->mode == 3)
            delay = 5;
        s->task = func_080D6284(&s->sprite, &start, &end, delay, s->x_curve,
                                s->y_curve, 0, 1, owner);
        d->phase++;
        break;
    case 0x102:
        if (func_080D63C8(s->task)) {
            *s->status = 1;
            d->phase++;
        }
        break;
    case 0x103:
        if (*s->status == 2) {
            func_0801115C(s->sprite, 1);
            func_08011014(s->sprite, data_0839F294[s->direction]);
            func_080D5C20(s->task);
            d->phase++;
        }
        break;
    case 0x104:
        if (func_080D6478(s->task)) {
            func_08011014(s->sprite, data_0839F294[s->direction] + 5);
            flags = (s->mode & 1) ? 0x10 : 8;
            if (s->mode != 3) {
                s->effect = func_080D5DD4(data_084FF654, 2, s->x1 - 1,
                                          s->y1 + 4, 0x369, 6, 0);
                s->animation = func_080DFD8C(data_0839F26C, 1, flags | 4, 0, owner);
            }
            s->timer = 2;
            d->phase++;
        }
        break;
    case 0x105:
        if (--s->timer == 0) {
            func_08011014(s->sprite, 0);
            func_08011198(s->sprite);
            *s->status = 3;
            s->timer = 2;
            d->phase++;
        }
        break;
    case 0x106:
        if (s->timer != 0 && --s->timer != 0)
            break;
        s->task = func_080D6530(s->task);
        if (s->task == 0) {
            s->effect = func_08011484(s->effect);
            if (s->effect == 0) {
                func_08011428(s->sprite);
                s->sprite = 0;
                *s->status = 4;
                d->phase = 2;
            }
        }
        break;
    case 1:
        break;
    }
    return 0;
}
