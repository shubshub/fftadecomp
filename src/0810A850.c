#include "control_flags.h"

/* Target 0x0810A850, complete [0x0810A850, 0x0810AC28), 984 bytes. */

/* Local access views; original declaration types and extents are unknown. */
typedef struct {
    u16 phase;
    u16 unknown_02;
    void *actor;
    u32 unknown_08;
    u32 flags;
    u8 unknown_10[4];
    u16 index;
    u16 variant;
    u32 unknown_18;
} Descriptor0810A850;

typedef struct {
    s16 value;
    u16 unknown_02;
    u32 unknown_04[2];
} Motion0810A850;

typedef struct {
    u16 countdown;
    u8 index;
    u8 count;
    u8 variant;
    u8 mode;
    s16 x;
    s16 y;
    u8 ready;
    u8 unknown_0B;
    void *children[4];
    void *object;
    void *actor_object;
    void *first_child;
    void *second_child;
    void *top;
    void *bottom;
    Motion0810A850 first;
    Motion0810A850 second;
    void *animation_child;
    void *effect_child;
    void *initial_child;
    void *actor;
    void *record_child;
} Payload0810A850;

typedef struct {
    s16 x;
    s16 y;
} Offset0810A850;

typedef struct {
    Offset0810A850 entry[4];
} Offsets0810A850;

extern const u8 data_083A1C60[];
extern const u8 data_083A1CA0[];
extern const void *const data_083A1C98[];
extern const Offsets0810A850 data_08149EF4;
extern const u8 data_0894DE60[];
extern const u8 data_083A1CA4[];
extern const u8 data_0894AC90[];

/* Prototypes describe the argument values used at these call sites. */
extern void *func_080E03F8(void *, const void *, u8, u8, u32, void *);
extern u8 func_080DD494(void *);
extern void func_080D38B4(void);
extern void *func_080E05DC(void *);
extern void *func_080DDF68(void *, void **, u16, u8, u8 *, const void *,
                          u16, u16, void *);
extern void *func_080D3E9C(const void *, void *);
extern void func_080DBDC8(void *, s16 *, s16 *);
extern s8 func_080DBC88(void *);
extern void func_080E0608(Motion0810A850 *, s16, s16, s16);
extern void *func_080DAB84(int, int, int, void *);
extern void func_080D9BA8(void *, u8);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void func_080E064C(Motion0810A850 *);
extern void func_080DAC40(void *, s16, s16, u16);
extern u8 func_080E0690(Motion0810A850 *);
extern void *func_080D3F08(void *);
extern void func_080D4020(void);
extern void *func_080D4704(const void *, void *);
extern void *func_080D9B64(void *);
extern void *func_080D4774(void *);
extern void *func_080DD214(void *, int, int, void *);
extern void *func_080DD4A4(void *, u8);
extern void *func_080DD4C4(void *);
extern void func_080DB838(void *);
extern u8 func_080D8B4C(void);
extern u8 func_080E0570(void **, u16);
extern u32 func_0810A6E8(void *, void *, void *);
extern void *func_08005B6C(u32 (*callback)(void *, void *, void *), u32,
                           Descriptor0810A850 *, void *);
extern u8 func_080DD580(void *);
extern void *func_080DBA5C(void *);

u32 func_0810A850(void *task, Descriptor0810A850 *descriptor,
                  Payload0810A850 *payload)
{
    Offsets0810A850 offsets;
    Descriptor0810A850 params;
    u8 animation;
    u16 code;
    u8 corner;
    u8 slot;

    switch (descriptor->phase) {
    case 0:
        payload->variant = descriptor->variant;
        payload->actor = descriptor->actor;
        animation = 2;
        if (payload->variant != 0)
            animation = 0;
        if (descriptor->flags & 2)
            payload->mode = 1;
        payload->initial_child = func_080E03F8(payload->actor, data_083A1C60,
            animation, 7, 0, task);
        payload->count = func_080DD494(payload->actor);
        break;
    case 1:
        func_080D38B4();
        break;
    case 0x100:
        payload->initial_child = func_080E05DC(payload->initial_child);
        if (payload->initial_child != 0)
            break;
        if (payload->variant != 0) {
            payload->countdown = 20;
            descriptor->phase = 0x104;
            break;
        }
        code = 84;
        if (payload->mode != 0)
            code = 52;
        payload->animation_child = func_080DDF68(payload->actor,
            &payload->object, code, data_083A1CA0[payload->mode],
            &payload->ready, data_083A1C98[payload->mode], 0, 0, task);
        descriptor->phase++;
        break;
    case 0x101:
        offsets = data_08149EF4;
        if (payload->ready == 0)
            break;
        payload->first_child = func_080D3E9C(data_0894DE60, task);
        g_control_flags_03000940.winin_lo = 0x1f;
        g_control_flags_03000940.winin_hi = 0x3f;
        g_control_flags_03000940.winout_lo = 0x1f;
        g_control_flags_03000940.win0h_hi = 0;
        g_control_flags_03000940.win0h_lo = 0;
        g_control_flags_03000940.win0v_hi = 0;
        g_control_flags_03000940.win0v_lo = 0xff;
        g_control_flags_03000940.win1h_hi = 0;
        g_control_flags_03000940.win1h_lo = 0;
        g_control_flags_03000940.win1v_hi = 0;
        g_control_flags_03000940.win1v_lo = -1;
        g_control_flags_03000940.display |= 0x6000;
        func_080DBDC8(payload->object, &payload->x, &payload->y);
        corner = func_080DBC88(payload->object);
        payload->x += offsets.entry[corner].x;
        payload->y += offsets.entry[corner].y;
        func_080E0608(&payload->first, 0, 154, 80);
        func_080E0608(&payload->second, 0, 154, 76);
        payload->countdown = 4;
        payload->top = func_080DAB84(1, 0, 0, task);
        payload->bottom = func_080DAB84(0, 0, 0, task);
        func_080D9BA8(payload->top, 1);
        func_080D9BA8(payload->bottom, 1);
        payload->record_child = func_080DFD8C(data_083A1CA4, 1, 4, 0, task);
        descriptor->phase++;
        break;
    case 0x102:
        func_080E064C(&payload->first);
        func_080DAC40(payload->top, payload->x, payload->y,
            payload->first.value);
        if (payload->countdown != 0) {
            payload->countdown--;
            break;
        }
        func_080E064C(&payload->second);
        func_080DAC40(payload->bottom, payload->x, payload->y,
            payload->second.value);
        if (func_080E0690(&payload->first) == 0)
            break;
        if (func_080E0690(&payload->second) == 0)
            break;
        payload->first_child = func_080D3F08(payload->first_child);
        if (payload->first_child != 0)
            break;
        g_control_flags_03000940.display &= 0x9fff;
        func_080D4020();
        payload->second_child = func_080D4704(data_0894AC90, task);
        descriptor->phase++;
        break;
    case 0x103:
        payload->top = func_080D9B64(payload->top);
        if (payload->top != 0)
            break;
        payload->bottom = func_080D9B64(payload->bottom);
        if (payload->bottom != 0)
            break;
        payload->second_child = func_080D4774(payload->second_child);
        if (payload->second_child != 0)
            break;
        if (func_080DD494(payload->actor) == 0) {
            payload->effect_child = func_080DD214(payload->object, 0, 0, task);
            descriptor->phase = 0x106;
            break;
        }
        payload->countdown = 20;
        descriptor->phase++;
        break;
    case 0x104:
        if (--payload->countdown != 0)
            break;
        payload->actor_object = func_080DD4A4(payload->actor, payload->index);
        func_080DB838(func_080DD4C4(payload->actor_object));
        descriptor->phase++;
    case 0x105:
        if (func_080D8B4C() != 0)
            break;
        func_080E0570(payload->children, 4);
        slot = payload->index & 3;
        params.index = payload->index;
        params.variant = payload->mode;
        params.actor = payload->actor_object;
        payload->children[slot] = func_08005B6C(func_0810A6E8, 0x24, &params,
            task);
        payload->index++;
        if (payload->index == payload->count) {
            descriptor->phase++;
            break;
        }
        payload->countdown = 64;
        if (func_080DD580(payload->actor_object) == 0)
            payload->countdown = 30;
        descriptor->phase = 0x104;
        break;
    case 0x106:
        if (func_080E0570(payload->children, 4) == 0)
            break;
        payload->effect_child = func_080DBA5C(payload->effect_child);
        if (payload->effect_child != 0)
            break;
        descriptor->phase = 2;
        break;
    }
    return 0;
}
