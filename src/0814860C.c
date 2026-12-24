typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct {
    u16 unknown_00[2];
    u16 unknown_04;
    u16 unknown_06;
    u16 unknown_08;
    u16 unknown_0A;
    u32 unknown_0C;
} EffectControl;

typedef struct {
    u16 state;          /* 0 when unused; src/08148518.c turns 1 into 2 and
                         * src/0814852C.c turns 2 back into 1 */
    u8 unknown_02[0xA];
    EffectControl control;
} Effect;

/* Complete [0x0814860C, 0x0814862C): 32 bytes, 16 instructions.
 * 10b5031c0c1c1204120c1888181c0c30002181800181c460428110bc01bc0047 */
void func_0814860C(Effect *effect, u32 value, u16 limit)
{
    /* plausible: identical arms whose test the ROM keeps (maintainer ruling
     * on shubshub/fftadecomp-kit#201, 2026-11-25): the state is loaded at
     * 0x08148616 and not used, and the arms were merged into the one copy at
     * 0x08148618-0x08148624.  The test is not against 0: an arm that knows
     * the state is 0 stores the loaded register, and the ROM sets its own
     * zero at 0x0814861C.  Which other value it names cannot be read. */
    if (effect->state == 1) {
        EffectControl *control = &effect->control;

        control->unknown_04 = 0;
        control->unknown_08 = 0;
        control->unknown_0C = value;
        control->unknown_0A = limit;
    } else {
        EffectControl *control = &effect->control;

        control->unknown_04 = 0;
        control->unknown_08 = 0;
        control->unknown_0C = value;
        control->unknown_0A = limit;
    }
}
