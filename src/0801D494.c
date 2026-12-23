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
    u8 unknown_2C[0x228 - 0x2C];
    u8 refresh;
    u8 unknown_229[3];
    u8 pendingPrimaryLayer;
    u8 pendingSecondaryLayer;
    u8 unknown_22E[0x248 - 0x22E];
    void *primaryResource;
    void *secondaryResource;
} LayerState;

extern LayerState g_state_02007F40;
extern u8 func_0801E648(void);
extern u8 func_0801E658(void);
extern void func_0801E458(u8 layer, u8 format, u8 mode, s16 x, s16 y,
                          void *source, void *destination);
extern u16 func_080035A8(u8 layer);
extern void func_08148498(void *resource);

/* Complete target: [0x0801D494, 0x0801D58C), 248 bytes. */
void func_0801D494(void)
{
    LayerState *state = &g_state_02007F40;
    u16 x = state->viewportX - state->originX;
    u16 y = state->viewportY - state->originY;

    state->primaryLayer = state->pendingPrimaryLayer;
    state->secondaryLayer = state->pendingSecondaryLayer;

    if (func_0801E648())
    {
        func_0801E458(state->primaryLayer, state->format, state->primaryMode,
                      (s16)x, (s16)y, state->source, state->primaryDestination);
        g_control_flags_03000940.display |= func_080035A8(state->primaryLayer);
        g_control_flags_03000940.display &= ~func_080035A8(3);
    }

    if (func_0801E658())
    {
        func_0801E458(state->secondaryLayer, state->format, state->secondaryMode,
                      (s16)x, (s16)y, state->source, state->secondaryDestination);
        g_control_flags_03000940.display |= func_080035A8(state->secondaryLayer);
        g_control_flags_03000940.display &= ~func_080035A8(2);
    }

    state->refresh = 0;
    func_08148498(state->primaryResource);
    state->primaryResource = 0;
    func_08148498(state->secondaryResource);
    state->secondaryResource = 0;
}
