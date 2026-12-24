#include "ffta.h"

// Target 0x080E11C4, 484 bytes (complete span including literal pools).

typedef struct {
    u16 phase;
    u8 unknown_02[2];
    void *object;
    void *unknown_08;
    u8 unknown_0C[8];
    u16 selector;
    u16 unknown_16;
    u8 unknown_18[4];
} Descriptor080E11C4;

typedef struct {
    u16 countdown;
    u8 selector;
    u8 ready;
    s16 x;
    s16 y;
    void *object;
    void *outputs[4];
    void *coordinate_child;
    void *transition_child;
    void *fade_child;
    void *event_child;
    void *record_child;
    void *final_record_child;
    void *unknown_34;
} Work080E11C4;

extern const u8 data_08395AA8[];
extern const void *const data_08395A4C[];
extern const u8 data_08395ADC[][8];
extern const u8 data_08395B7C[];
extern u16 data_03003920[];

extern void func_080DE10C(void *object, u16 command);
extern void *func_080DE4B0(void *object, u8 *result, u8 mode, s8 event,
                           s8 repeat_count, u8 delay, u16 initial_delay,
                           void *parent);
extern void func_080DBDC8(void *object, s16 *x, s16 *y);
extern void *func_080D6098(s16 x, s16 y, s16 z, u8 mode, u16 count,
                           void **outputs, const void *entries, void *parent);
extern void *func_080DFD8C(const void *records, u8 count, u16 flags,
                           u16 delay, void *parent);
extern u32 func_080E0CC4(void *task, void *descriptor, void *payload);
extern void *func_08005B6C(u32 (*callback)(void *task, void *descriptor,
                                           void *payload),
                           u16 payload_size, void *descriptor, void *parent);
extern void func_080DE2D0(u8 selector, void *skip, void *argument);
extern void *func_080D6134(void *handle);
extern void *func_080DBA5C(void *object);
extern void *func_080E051C(void *object);
extern void *func_080DF9AC(u8 selector, void *object, void *argument,
                           u16 duration, u16 first, void *parent);
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_08141868(const void *source, void *destination, u32 control);

/*
 * Clear two runs of the palette buffer and the last two tiles at 0x0600FFC0:
 * CpuFill16(0, ..., 0x80), CpuFill16(0, ..., 0xE0) and CpuFastFill(0, ...,
 * 0x40) of the SDK (pret include/gba/macro.h), written out.  An inline
 * function: its three zeros share one 8-byte frame at sp+0x2C, after
 * the child task's descriptor.  The ROM keeps that frame's address in r5
 * (0x080E1354) and stores the third zero through it (0x080E1378,
 * str r6, [r5, #4]), but forms sp+0x2E by itself for the second
 * (0x080E1364).  The word is the SDK's vu32 temporary: a plain u32 lies
 * outside the inlined frame and is stored at [sp, #0x30].  The ROM has no
 * trace of the SDK's vu16 for the two halfwords, so they are plain here.
 */
static inline void clear_layers(void)
{
    {
        u16 tmp = 0;
        func_0814186C(&tmp, data_03003920, 0x01000040);
    }
    {
        u16 tmp = 0;
        func_0814186C(&tmp, data_03003920 + 0x100, 0x01000070);
    }
    {
        volatile u32 tmp = 0;
        func_08141868((void *)&tmp, (void *)0x0600FFC0, 0x01000010);
    }
}

u32 func_080E11C4(void *task, Descriptor080E11C4 *descriptor, Work080E11C4 *work)
{
    switch (descriptor->phase) {
    case 0:
        work->selector = descriptor->selector;
        work->object = descriptor->object;
        work->unknown_34 = descriptor->unknown_08;
        break;
    case 1:
        break;
    case 0x100:
        func_080DE10C(work->object, 0x3C);
        work->event_child = func_080DE4B0(work->object, &work->ready, 1, -1,
                                          0, 50, 0, task);
        descriptor->phase++;
        break;
    case 0x101: {
        Descriptor080E11C4 transition;

        if (work->ready == 0)
            break;
        func_080DBDC8(work->object, &work->x, &work->y);
        work->coordinate_child = func_080D6098(work->x, work->y, 0, 0,
            data_08395AA8[work->selector], work->outputs,
            data_08395A4C[work->selector], task);
        work->record_child = func_080DFD8C(data_08395ADC[work->selector], 1,
                                           4, 0, task);
        transition.selector = work->selector;
        transition.object = work->object;
        work->transition_child = func_08005B6C(func_080E0CC4, 0x2C,
                                               &transition, task);
        func_080DE2D0(6, 0, work->object);
        descriptor->phase++;
        break;
    }
    case 0x102:
        work->coordinate_child = func_080D6134(work->coordinate_child);
        if (work->coordinate_child)
            break;
        work->event_child = func_080DBA5C(work->event_child);
        if (work->event_child)
            break;
        work->transition_child = func_080E051C(work->transition_child);
        if (work->transition_child)
            break;
        work->final_record_child = func_080DFD8C(data_08395B7C, 1, 4, 0, task);
        work->countdown = 10;
        descriptor->phase++;
        break;
    case 0x103:
        if (--work->countdown != 0)
            break;
        work->fade_child = func_080DF9AC(5, 0, work->object, 16, 0, task);
        descriptor->phase++;
        break;
    case 0x104:
        work->fade_child = func_080DBA5C(work->fade_child);
        if (work->fade_child)
            break;
        clear_layers();
        descriptor->phase = 2;
        break;
    }
    return 0;
}
