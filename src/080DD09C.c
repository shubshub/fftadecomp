/* 0x080DD09C: complete 270-byte caller, including both callback literals.
 * f0b557464e464546e0b497b0071c14911f982099219c229d249e1206120e15921b041b0c
 * 9c460004000c80460904090c8a462404240c16942d042d0ca9463604330cb889c0090121
 * 00220840012800d10122141c002c35d0149800284ed00097684615a90978017106224271
 * 6946042088716846c27162461004001401214942884201d0684642714646300400148842
 * 01d068468671524610040014884201d06846c271149e029603aa16a8008890824946d182
 * 6e4604960148382117e000005dc50d081b04191401204042814215d01b0c386815211e22
 * 119011a80171c480427103810aaa9582506003480c21239b28f7eefc03e00000d5ca0d08
 * 002017b038bc9846a146aa46f0bc02bc0847
 */
#include "ffta.h"

/* The members are named as in the two tasks this starts: func_080DC55C
 * (src/080DC55C.c) and func_080DCAD4 (src/080DCAD4.c). */
typedef struct Object080DD09C {
    void *value;
    u8 unknown_04[8];
    u16 flags;
} Object080DD09C;

typedef struct Parameters080DC55C {
    Object080DD09C *object;
    u8 kind;
    u8 unknown_05;
    u8 unknown_06;
    u8 unknown_07;
    const void *script;
} Parameters080DC55C;

typedef struct SchedulerDescriptor080DC55C {
    u16 state;
    u8 unknown_02[2];
    const Parameters080DC55C *parameters;
    u8 unknown_08[12];
    u16 delay;
    u16 flags;
    u8 unknown_18[4];
} SchedulerDescriptor080DC55C;

typedef struct SchedulerPayload080DCAD4 {
    void *object;
    u8 effect;
    u8 delay;
    u16 value;
    u16 timer;
} SchedulerPayload080DCAD4;

typedef struct SchedulerDescriptor080DCAD4 {
    u16 state;
    u8 unknown_02[2];
    SchedulerPayload080DCAD4 *payload;
    u8 unknown_08[12];
    u16 flags;
    u8 unknown_16[6];
} SchedulerDescriptor080DCAD4;

typedef u32 (*TaskCallback)(void *task, void *descriptor, void *payload);

u32 func_080DC55C(void *task, void *descriptor, void *payload);
u32 func_080DCAD4(void *task, void *descriptor, void *payload);
void *func_08005B6C(TaskCallback callback, u16 payload_size,
                    void *descriptor, void *parent);

/* The same test as func_080DD580 (src/080DD580.c), with the flag read in one
 * expression: 0x080DD0DE-0x080DD0EE.  No instruction shows the type of the
 * narrow local; s16 gives the same bytes. */
static inline u8 object_enabled(const Object080DD09C *object)
{
    s8 temp = (object->flags >> 7) & 1;
    u8 result = 0;

    if (temp == 1)
        result = 1;
    return result;
}

/* start_task of func_080DCF64 (src/080DCF64.c) and func_080DD8C4
 * (src/080DD8C4.c). */
static inline void *start_task(const Parameters080DC55C *parameters,
                               u16 delay, u16 flags, void *parent)
{
    SchedulerDescriptor080DC55C descriptor;

    descriptor.delay = delay;
    descriptor.flags = flags;
    descriptor.parameters = parameters;
    return func_08005B6C(func_080DC55C, 0x38, &descriptor, parent);
}

/* An inlined copy of func_080DD1AC (src/080DD1AC.c): 0x080DD16C-0x080DD18C. */
static inline void *start_effect(void *object, u8 effect, s16 value, u8 delay,
                                 u16 flags, u16 timer, void *parent)
{
    SchedulerDescriptor080DCAD4 descriptor;
    SchedulerPayload080DCAD4 payload;

    payload.object = object;
    payload.effect = effect;
    payload.value = value;
    payload.delay = delay;
    payload.timer = timer;
    descriptor.flags = flags;
    descriptor.payload = &payload;
    return func_08005B6C(func_080DCAD4, 0xC, &descriptor, parent);
}

/* func_080DCFE4 (src/080DCFE4.c) with the three default bytes replaceable:
 * -1 keeps a default, and a timer of -1 starts nothing. */
void *func_080DD09C(Object080DD09C *object, const void *script, u8 kind,
                    s16 override_05, s16 override_06, s16 override_07,
                    u16 delay, u16 flags, void *parent, s16 timer)
{
    Parameters080DC55C parameters;

    if (object_enabled(object)) {
        if (script == 0)
            return 0;
        parameters.object = object;
        parameters.kind = kind;
        parameters.unknown_05 = 6;
        parameters.unknown_06 = 4;
        parameters.unknown_07 = 6;
        if (override_05 != -1)
            parameters.unknown_05 = override_05;
        if (override_06 != -1)
            parameters.unknown_06 = override_06;
        if (override_07 != -1)
            parameters.unknown_07 = override_07;
        parameters.script = script;
        return start_task(&parameters, delay, flags, parent);
    } else {
        if (timer == -1)
            return 0;
        return start_effect(object->value, 0x15, 0, 0x1E, flags, timer,
                            parent);
    }
}
