#include "ffta.h"

/* Complete [0x080D3024, 0x080D3208): 484 bytes, 217 instructions and four
 * literal words. */

/* A sprite object from +0x18 on, which is what func_08010FEC returns.  The
 * object's setters name the fields: func_0801093C (list, mode, position),
 * func_080112CC (scale and angle), func_080112E8 (double_size); sort_key and
 * priority are as in src/080105C4.c. */
typedef struct {
    const void *image;
    u8 list;
    u8 mode;
    s16 x;
    s16 y;
    s16 z;
    u8 affine;
    u8 object_mode;
    u8 mosaic;
    u8 color_mode;
    u8 flip_x;
    u8 flip_y;
    u8 oam_priority;
    s8 palette;
    s16 tile;
    s16 sort_key;
    s8 priority;
    u8 double_size;
    s16 scale_x;
    s16 scale_y;
    u16 angle;
} Sprite080D3024;

/* src/08011634.c fills it, src/08011690.c advances it. */
typedef struct {
    void **head;
    void *current;
} ListIterator080D3024;

extern void func_0801E6F0(u16 *x, u16 *y);
extern void func_08011634(ListIterator080D3024 *iterator);
extern void *func_08011690(ListIterator080D3024 *iterator);
extern u8 func_080110D8(void *object);
extern Sprite080D3024 *func_08010FEC(void *object);
extern void func_0801C984(s16 x, s16 y, s16 z, s16 *screen_x, s16 *screen_y);
extern void func_0808EFCC(void *target, s16 x, s16 y, s16 z);
extern void func_08001F34(const void *image, s32 x, s32 y, u8 object_mode,
                          u8 mosaic, u8 color_mode, u8 flip_x, u8 flip_y,
                          u32 tile, u8 priority, u32 palette);
extern void func_080018A0(const void *image, s32 x, s32 y, u8 object_mode,
                          u8 mosaic, u8 color_mode, u32 tile, u8 priority,
                          u32 palette, s16 scale_x, s16 scale_y, u16 angle,
                          u8 double_size);
/* IWRAM routines of the render objects (src/08A39708.c, src/08A39720.c,
 * src/08A39770.c, src/08A398A8.c).  The ROM passes the tile and the palette
 * zero-extended (ldrh at 0x080D318E, ldrb at 0x080D3192), and the priority
 * narrowed to s8 (0x080D31CC-0x080D31CE). */
extern void (*data_08394034[])(void *target, u8 object_mode, u8 mosaic,
                               u8 color_mode, u16 tile, u8 palette);
extern const u8 *(*data_08394038[])(void *target, const void *image);
extern void (*data_08394040[])(void *target, s8 priority);
extern void (*data_0839404C[])(void *target, u8 flip_x, u8 flip_y);

/* Drawn for each kind of position.  The ROM has the affine call twice, at
 * 0x080D3096-0x080D30C4 and 0x080D311C-0x080D314C, and narrows the position to
 * s16 before it (0x080D3078-0x080D307A, 0x080D3082-0x080D3084) although both
 * renderers take s32: the parameters here are s16. */
static inline void draw_sprite(Sprite080D3024 *sprite, s16 x, s16 y)
{
    if (sprite->affine == 0)
        func_08001F34(sprite->image, x, y, sprite->object_mode, sprite->mosaic,
                      sprite->color_mode, sprite->flip_x, sprite->flip_y,
                      sprite->tile, sprite->oam_priority, sprite->palette);
    else
        func_080018A0(sprite->image, x, y, sprite->object_mode, sprite->mosaic,
                      sprite->color_mode, sprite->tile, sprite->oam_priority,
                      sprite->palette, sprite->scale_x, sprite->scale_y,
                      sprite->angle, sprite->double_size);
}

/* Draw the sprites func_080110D8 selects (mode 0 at a screen position, mode 1
 * at a map position, any other mode with flag 0x80 at a world position) and
 * hand the rest to the render objects.  func_080105C4 keeps the selected ones
 * in front of the others in the list, so the first other one ends the first
 * loop.  func_080D36B0 passes the 16 render objects that func_080D3208
 * allocates; the ROM does not check i against 16. */
void func_080D3024(void **targets)
{
    u16 origin_x;
    u16 origin_y;
    s16 screen_x;
    s16 screen_y;
    ListIterator080D3024 iterator;
    void *object;
    Sprite080D3024 *sprite;
    s32 i;

    func_0801E6F0(&origin_x, &origin_y);
    func_08011634(&iterator);
    for (;;) {
        object = func_08011690(&iterator);
        if (object == 0)
            return;
        if (!func_080110D8(object))
            break;
        sprite = func_08010FEC(object);
        if (sprite->mode == 0) {
            draw_sprite(sprite, sprite->x, sprite->y);
        } else if (sprite->mode == 1) {
            draw_sprite(sprite, sprite->x - origin_x, sprite->y - origin_y);
        } else {
            func_0801C984(sprite->x, sprite->y, sprite->z, &screen_x,
                          &screen_y);
            draw_sprite(sprite, screen_x, screen_y);
        }
    }
    i = 0;
    do {
        sprite = func_08010FEC(object);
        data_08394038[0](targets[i], sprite->image);
        data_08394034[0](targets[i], sprite->object_mode, sprite->mosaic,
                         sprite->color_mode, sprite->tile, sprite->palette);
        func_0808EFCC(targets[i], sprite->x, sprite->y, sprite->z);
        data_0839404C[0](targets[i], sprite->flip_x, sprite->flip_y);
        if (sprite->priority != 0)
            data_08394040[0](targets[i], -sprite->priority);
        i++;
    } while ((object = func_08011690(&iterator)) != 0);
}
