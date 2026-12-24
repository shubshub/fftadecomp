#include "ffta.h"

typedef struct {
    s8 x;
    s8 height;
    s8 y;
} TilePosition0801CA98;

typedef struct {
    s16 x;
    s16 height;
    s16 y;
} WorldPosition0801CA98;

/* The conversion of src/0801CAB8.c. */
static inline void tile_to_world(s16 x, s16 height, s16 y,
                          s16 *world_x, s16 *world_height, s16 *world_y)
{
    *world_x = x * 32 + 16;
    *world_height = height * 16;
    *world_y = y * 32 + 16;
}

/* Complete [0x0801CA98, 0x0801CAB8): 32 bytes, 16 instructions. */
void func_0801CA98(const TilePosition0801CA98 *tile,
                   WorldPosition0801CA98 *world)
{
    tile_to_world(tile->x, tile->height, tile->y,
                  &world->x, &world->height, &world->y);
}
