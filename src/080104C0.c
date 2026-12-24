#include "ffta.h"

typedef struct {
    u8 unknown_000[6];
    u16 flags;
    u8 unknown_008[0x288];
    u16 field_290;
    u16 field_292;
    u16 field_294;
    u16 field_296;
} RenderState;

extern RenderState *func_0800C614(void *object);

/* Complete [0x080104C0, 0x08010514): 84 bytes, 36 instructions. */
void func_080104C0(void *object, u8 enabled)
{
    RenderState *state = func_0800C614(object);

    if (enabled) {
        state->field_290 = 120;
        state->field_292 = 80;
        state->field_294 = 0x100;
        state->field_296 = 0x100;
        state->flags |= 4;
    } else {
        state->flags &= 0xFFFB;
    }
}
