#include "ffta.h"
#include "control_flags.h"

/* Target: complete [0x080F7B18, 0x080F7EC0), 936 bytes, 391 instructions,
 * including the literal pools between the cases:
 * f0b5474680b48db080460f1c151c3b8881204000834200d1d6e083420fdc012b3ed0012b02dc002b1ad0b6e180204000
 * 834238d00130834200d19fe0ade182204000834200d1ebe0834200dadce00130834200d14de10130834200d17ae19ce1
 * ab711420395e0c48814201d10120a871f88a28707c686c6205220006002800d000220649009340460190201c0023e8f7
 * 27fce86281e100004701000008bd3908dbf77cfe79e1e86ae8f70cfde862002800d072e1ae79012e1cd1144c0096201c
 * 062101220623dcf7f7fc11480096072101220123dcf7f0fc0096201c082101220623dcf7e9fc0b480096062100220223
 * dcf7e2fc2878002810d0686ae5f73efce87001206870044846e10000f0a78e081ca88e0824ab8e08050100009024a879
 * 01280dd1686ae5f71dfce5f761fd0004000c612801d1542402e0652800d15824686a291c28312a1c0c3200920a4a0192
 * 00220292039242460492221c0123e6f777f9a864a86a291c08312a1c0a32e4f79ff8388801300fe1b4bd3908287b0028
 * 00d10ae10821685e0a22a95e012200922a1c303201920a4a02924246039200220123def7edf968630648414600910121
 * 04220023e8f75ef8e86438880130ebe074bd3908bcbd3908686bdef727fa041c6c63002c00d0e0e0a86a0021e6f762fb
 * a86ce3f7a9fea86a2a1c0c32054b00940194414602910121e6f7f0fba86438880130c9e0b8bd3908287b002800d1c4e0
 * 686ae0f7d3ff0420a88038880130bbe0a888002805d00138a8800004002800d0b3e0e0f7fffe0006002800d0ade0686a
 * 6c46163405a9221ce0f77aff05a80022835e0021605e0090002002210022dcf741fe0c490c4a00200623dcf7effea863
 * 02200bf70dfc094a11880143118008484146dcf77ff8e863a87900280cd105480be000004cf48e089d03000040090003
 * 1cd99408f0ab94080d484146dcf79efc28640c4842460092012104220023e7f7d9ffe864686a002128224346e0f79efd
 * e8700006002807d1832040005ce0000040ac9408c4bd3908142068703888013052e02e1c1036301c0521e8f7adfb6878
 * 013868700006002847d106aca988a182a879e082686a0906090ee5f737fb60600b482421221c43460df794fea9888900
 * 7118086028206870a8880130a8800004000ced78a84228d13888013024e00000357a0f08281c10300521e8f77dfb0006
 * 00281ad0a86b0021dcf754ffa863002813d1e86bdcf73cf8e86300280dd1286cdcf76cfc2864002807d1a86ae6f7a4f9
 * 0006002801d00220388000200db008bc9846f0bc02bc0847
 */

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *object;
    u8 unknown_08[12];
    s16 selector;
    u16 flag;
} Descriptor080F7B18;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *primary;
    u8 unknown_08[12];
    u16 flags;
    u16 variant;
    u32 unknown_18;
} Descriptor080F7A34;

typedef struct {
    u8 flag;
    u8 timer;
    u8 unknown_02;
    u8 count;
    u16 step;
    u8 variant;
    u8 unknown_07;
    s16 x;
    s16 y;
    u8 ready;
    u8 unknown_0D[3];
    void *tasks[5];
    void *object;
    void *output;
    void *setup_child;
    void *outputs[1];
    void *coordinate_child;
    void *display;
    void *script;
    void *auxiliary;
    u32 unknown_44;
    void *output_child;
    void *record_child;
} State080F7B18;

extern const u8 data_0839BD08[];
extern const u8 data_0839BD74[];
extern const u8 data_0839BDB4[];
extern const u8 data_0839BDB8[];
extern const u8 data_0839BDBC[];
extern const u8 data_0839BDC4[];
extern const u8 data_088EA7F0[];
extern const u8 data_088EA81C[];
extern const u8 data_088EAB24[];
extern const u8 data_088EF44C[];
extern const u8 data_0894ABF0[];
extern const u8 data_0894AC40[];
extern const u8 data_0894D91C[];

extern void *func_080E03F8(void *, const void *, u8, u8, u32, void *);
extern void func_080D38B4(void);
extern void *func_080E05DC(void *);
extern void func_080D45D0(const void *, u8, u8, u8, u8);
extern u8 func_080DD494(void *);
extern void *func_080DD47C(void *);
extern u16 func_080DD708(const void *);
extern void *func_080DDF68(void *, void **, u16, u8, u8 *, const void *, u16,
                           u16, void *);
extern void func_080DBDC8(void *, s16 *, s16 *);
extern void *func_080D6098(s16, s16, u16, u8, u16, void *, const void *,
                           void *);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void *func_080D6134(void *);
extern void func_080DE3BC(void *, u8);
extern void func_080DBA50(void *);
extern void *func_080DE4F4(void *, u8, u8 *, const void *, u16, u16, void *);
extern void func_080D8CD4(void *);
extern u8 func_080D8B4C(void);
extern void func_080D8C58(void *, s16 *, s16 *);
extern void func_080D49FC(u8, u8, u16, s16, s16);
extern void *func_080D4B64(u8, const void *, u16, u8);
extern u32 func_080035A8(u8);
extern void *func_080D3E9C(const void *, void *);
extern void *func_080D4704(const void *, void *);
extern u8 func_080D8924(void *, u8, u16, void *);
extern u8 func_080E0570(void **, u16);
extern void *func_080DD4A4(void *, u8);
extern u32 func_080F7A34(void *, Descriptor080F7A34 *, void *);
extern void *func_08005B6C(void *callback, int size,
                           Descriptor080F7A34 *descriptor, void *owner);
extern void *func_080D4D2C(void *, u8);
extern void *func_080D3F08(void *);
extern void *func_080D4774(void *);
extern u8 func_080DE1F0(void *);

u32 func_080F7B18(void *task, Descriptor080F7B18 *descriptor,
                  State080F7B18 *state)
{
    switch (descriptor->phase) {
    case 0: {
        u8 mode;

        state->variant = 0;
        if (descriptor->selector == 0x147)
            state->variant = 1;
        state->flag = descriptor->flag;
        state->object = descriptor->object;
        mode = 5;
        if (state->flag)
            mode = 0;
        state->setup_child = func_080E03F8(state->object, data_0839BD08,
                                           mode, 0, 0, task);
        break;
    }
    case 1:
        func_080D38B4();
        break;
    case 0x100: {
        u16 size;

        state->setup_child = func_080E05DC(state->setup_child);
        if (state->setup_child)
            break;
        if (state->variant == 1) {
            func_080D45D0(data_088EA7F0, 6, 1, 6, 1);
            func_080D45D0(data_088EA81C, 7, 1, 1, 1);
            func_080D45D0(data_088EA7F0, 8, 1, 6, 1);
            func_080D45D0(data_088EAB24, 6, 0, 2, 1);
        }
        if (state->flag) {
            state->count = func_080DD494(state->object);
            state->timer = 1;
            descriptor->phase = 0x105;
            break;
        }
        size = 0x90;
        if (state->variant == 1) {
            u16 kind = func_080DD708(func_080DD47C(state->object));

            if (kind == 0x61)
                size = 0x54;
            else if (kind == 0x65)
                size = 0x58;
        }
        state->output_child = func_080DDF68(state->object, &state->output,
            size, 1, &state->ready, data_0839BDB4, 0, 0, task);
        func_080DBDC8(state->output, &state->x, &state->y);
        descriptor->phase++;
        break;
    }
    case 0x101:
        if (!state->ready)
            break;
        state->coordinate_child = func_080D6098(state->x, state->y, 0, 1, 1,
            state->outputs, data_0839BD74, task);
        state->record_child = func_080DFD8C(data_0839BDBC, 1, 4, 0, task);
        descriptor->phase++;
        break;
    case 0x102:
        state->coordinate_child = func_080D6134(state->coordinate_child);
        if (state->coordinate_child)
            break;
        func_080DE3BC(state->output, 0);
        func_080DBA50(state->output_child);
        state->output_child = func_080DE4F4(state->output, 1, &state->ready,
                                            data_0839BDB8, 0, 0, task);
        descriptor->phase++;
        break;
    case 0x103:
        if (!state->ready)
            break;
        func_080D8CD4(state->object);
        state->step = 4;
        descriptor->phase++;
        break;
    case 0x104: {
        s16 x;
        s16 y;

        if (state->step != 0 && --state->step != 0)
            break;
        if (func_080D8B4C())
            break;
        func_080D8C58(state->object, &x, &y);
        func_080D49FC(0, 2, 0, x, y);
        state->display = func_080D4B64(0, data_088EF44C, 0x39D, 6);
        {
            u32 mask = func_080035A8(2);
            u16 flags = g_control_flags_03000940.display;

            flags |= mask;
            g_control_flags_03000940.display = flags;
        }
        state->script = func_080D3E9C(data_0894D91C, task);
        if (state->variant == 0)
            state->auxiliary = func_080D4704(data_0894ABF0, task);
        else
            state->auxiliary = func_080D4704(data_0894AC40, task);
        state->record_child = func_080DFD8C(data_0839BDC4, 1, 4, 0, task);
        state->count = func_080D8924(state->object, 0, 0x28, task);
        if (state->count == 0) {
            descriptor->phase = 0x106;
            break;
        }
        state->timer = 0x14;
        descriptor->phase++;
        break;
    }
    case 0x105: {
        Descriptor080F7A34 child;

        func_080E0570(state->tasks, 5);
        if (--state->timer)
            break;
        child.flags = state->step;
        child.variant = state->variant;
        child.primary = func_080DD4A4(state->object, state->step);
        state->tasks[state->step] = func_08005B6C(func_080F7A34, 0x24, &child,
                                                  task);
        state->timer = 0x28;
        state->step++;
        if (state->step == state->count)
            descriptor->phase++;
        break;
    }
    case 0x106:
        if (!func_080E0570(state->tasks, 5))
            break;
        state->display = func_080D4D2C(state->display, 0);
        if (state->display)
            break;
        state->script = func_080D3F08(state->script);
        if (state->script)
            break;
        state->auxiliary = func_080D4774(state->auxiliary);
        if (state->auxiliary)
            break;
        if (func_080DE1F0(state->output))
            descriptor->phase = 2;
        break;
    }
    return 0;
}
