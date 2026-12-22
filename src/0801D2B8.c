// Target: complete [0x0801D2B8, 0x0801D494), 476 bytes.
#include "ffta.h"
#include "control_flags.h"


typedef struct {
    u8 primaryLayer;
    u8 secondaryLayer;
    u8 primaryMode;
    u8 secondaryMode;
    u8 format;
    u8 unknown_05[0xB];
    void *source;
    void *primaryDestination;
    void *secondaryDestination;
    u8 unknown_1C[8];
    s16 viewportX;
    s16 viewportY;
    s16 originX;
    s16 originY;
} LayerState;

typedef void (*BufferInitializer)(void *destination, u32 size);

typedef struct {
    u8 active;
    u8 mode;
    u8 unknown_02;
    u8 unknown_03;
    u8 primaryLayer;
    u8 secondaryLayer;
    u16 unknown_06;
    u16 unknown_08;
    s16 x;
    s16 y;
    u8 unknown_0E[2];
    void *unknown_10;
    void *unknown_14;
    void *unknown_18;
    void *unknown_1C;
    void *unknown_20;
    void *unknown_24;
    u8 buffer[0x200];
} Secondary;

extern Secondary data_02008168;
extern BufferInitializer const g_callbacks_0836D4B8[];
extern u8 func_0801E648(void);
extern u8 func_0801E658(void);
/* The callee takes the last two as u32.  Here they are addresses. */
extern void func_0801E458(u8 layer, u8 format, u8 mode, s16 x, s16 y,
                          void *source, void *destination);
extern u16 func_080035A8(u8 layer);
extern void func_0801D938(void);
extern void func_0801D8E8(void);
extern void *func_08147FD8(u16, u16, s16, u16, u16);

void func_0801D2B8(u32 a, void *b, void *c, u8 d, u16 e, u8 f)
{
    Secondary *secondary = &data_02008168;
    LayerState *state = (LayerState *)((u8 *)secondary - 0x228);
    u16 width = state->viewportX - state->originX;
    u16 height = state->viewportY - state->originY;
    u16 baseX;
    u16 baseY;

    secondary->x = (state->viewportX & ~7) - 16;
    secondary->y = (state->viewportY & ~7) - 96;
    baseX = state->viewportX - secondary->x;
    baseY = state->viewportY - secondary->y;
    secondary->primaryLayer = state->primaryLayer;
    secondary->secondaryLayer = state->secondaryLayer;

    if (func_0801E648()) {
        func_0801E458(3, state->format, state->primaryMode, width,
                      height, state->source, state->primaryDestination);
        func_0801E458(1, 0, state->primaryMode, baseX, baseY, (void *)a, b);
        g_control_flags_03000940.display |= func_080035A8(3);
        g_control_flags_03000940.display &= ~func_080035A8(state->primaryLayer);
        state->primaryLayer = 3;
    }

    if (func_0801E658()) {
        func_0801E458(2, state->format, state->secondaryMode, width,
                      height, state->source, state->secondaryDestination);
        func_0801E458(0, 0, state->secondaryMode, baseX, baseY, (void *)a, c);
        g_control_flags_03000940.display |= func_080035A8(2);
        g_control_flags_03000940.display &= ~func_080035A8(state->secondaryLayer);
        state->secondaryLayer = 2;
    }

    secondary->unknown_02 = f;
    secondary->unknown_03 = d;
    secondary->unknown_14 = (void *)a;
    secondary->unknown_18 = b;
    secondary->unknown_1C = c;
    secondary->unknown_10 = (void *)0x02003CB0;
    secondary->unknown_06 = (a << 18) >> 23;
    secondary->unknown_08 = e;
    secondary->mode = 0;
    g_callbacks_0836D4B8[0](secondary->buffer, sizeof(secondary->buffer));
    secondary->active = 1;
    func_0801D938();
    func_0801D8E8();
    secondary->unknown_20 = func_08147FD8(0xA2, 7, -1, 8, 0);
    secondary->unknown_24 = func_08147FD8(0xA9, 7, -1, 8, 1);
}
