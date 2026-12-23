#include "polygon_scanline.h"

typedef struct {
    s16 x;
    s16 y;
    u16 unknown_04;
    u16 flags;
    PolygonSpan ranges[160];
    const u8 *data;
    u16 frame;
    u16 unknown_28E;
    PolygonScale scale;
} State;

/* The type is volatile.  0x0800E134 and 0x0800E136 load frame_count
 * (ldrb r0, [r1, #2]; ldrb r0, [r1, #3]) and nothing reads it: each
 * load's r0 is overwritten before any read (0x0800E136, then 0x0800E13A),
 * and agbcc deletes an unused load unless it is volatile.  The sibling
 * 0800E1A0 makes the same two loads (0x0800E1C2, 0x0800E1C4) and uses
 * them; here nothing uses them.  Admitted for this function alone by the
 * kit's volatile_objects.json entry (reviewed decision of 2026-11-19). */
typedef volatile struct __attribute__((packed)) {
    u16 width;
    s16 frame_count;
} FrameHeader;

State *func_0800C614(void *object);
void func_08010058(void *object, u16 first, u8 count, u8 start, u8 end);

/* Complete target: [0x0800E110, 0x0800E1A0), 144 bytes.
 * Target bytes: 70b583b0041cfef77dfa051cfa200090201c0021a022f52301f096ffa2218900681801688878c8780a784878040214430e1da321890068180088604380003618e98804200840002811d000202a5e02216b5e281c0830009001200190a421890068180290301c211c01f082f90ce000202a5e02216b5e281c0830009001200190301c211c01f0b8f803b070bc01bc0047
 */
void func_0800E110(void *object)
{
    State *state = func_0800C614(object);
    const u8 *data;
    s16 frame_count;
    u16 width;
    const PolygonPoint *frame_data;

    func_08010058(object, 0, 160, 245, 250);

    data = state->data;
    frame_count = ((const FrameHeader *)data)->frame_count;
    width = ((const FrameHeader *)data)->width;
    frame_data = (const PolygonPoint *)(data + 4);
    frame_data += state->frame * width;
    if (state->flags & 4) {
        func_0800F480(frame_data, width, state->x, state->y,
                      state->ranges, 1, &state->scale);
    } else {
        func_0800F308(frame_data, width, state->x, state->y,
                      state->ranges, 1);
    }
}
