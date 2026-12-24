#include "ffta.h"

/* Complete target [0x08140EB8, 0x08141316): 1118 bytes, 438 reachable
 * instructions.  A five-phase screen step of the 08140638/08140BAC family.
 * Nothing in the ROM reaches it: no literal word holds its address (at any
 * alignment), and no Thumb or ARM branch targets it.  The task runner
 * func_08141318 calls only the callbacks of the table that func_081413F8
 * installs (0x083A93A4, count 1), whose one entry is func_08140310; merged
 * 08140638 and 08140BAC are unreferenced in the same way.
 * Target bytes:
 * f0b583b0051c09060f0e002f16d022482c182068002816d120496818008800280cd0ce22d200a8180078002806d18021
 * 49000020202206f0effd2060164be818006800281dd014482c18206807f066fb002816d0206807f0ddfa00262660ce22
 * d200a918012008700d4bec182078002803d00320bff630ff26700848291804200880064968180088042800d9e2e18000
 * 044940180068874664060000740600006a060000600f1408740f1408ac101408a81114082c121408f8121408002f00d0
 * c3e1fff749f81148114c12490368201ca02201f061f9104a101c2080cd23db00ec182178c800401a80000c4940182818
 * 0b490c4a12698523db01bff671fd20780130032810d820700fe00000bcd4360860380003208b9908ffff0000f4050000
 * 64ba9808600e00032770104a9068002606800f49886806805068068048680680cd23db00ec182178c800401a80000949
 * 4018281852698023db000021bff684fd20780130032807d8207006e0600e0003800e0003f40500002670cd22d200ac18
 * 2178c800401a8000144bc018281814494a698023db000021bff666fd20780130032800d9002020700021a0229623db00
 * e818028002300131a029fad99620c0002918084a084b0320bff662fe0749681801210170064aa81801803be1f4050000
 * 800e000312000004010040206a060000740600000e482b181878022820d90320bff66afe0b496818002101700a4aac18
 * 2068002806d1802149000020202206f0fbfc2060054be9180420088012e10000690600006a0600006406000074060000
 * cd20c0002c182178c800401a8000224940182818214a1978c90089180968204a5269142300933c230193402302931e23
 * bff640fd20780130032800d900202070184aa918002008800022cf23db00ee18a0239620c0002918981a088002310132
 * a02af9d9104aa918002008800f4bea185088411c51800004c00b301811880180032313805088411c51800004c00b3018
 * 038002201080bde0f40500008c933a08600e00036c0600006e060000740600000f4829180888013008800022895e8800
 * 401840010b4c0c4be9180978c90009190422895e01f074fa0022000403149620c000291800269a4208da0e8008e00000
 * 6e0600008c933a0869060000981a088002310132a02aeed9074aa918074be8180078c00000190022895e0423c05e8142
 * 78db03482a180ee06e06000069060000740600000a482a181078411c022913d9117008496a185088013850800004c00b
 * cf23db00e9180918088810805ae0000069060000740600002a1c1f49c0004018006800231d4fcf21c9006e181c4c0188
 * 002900d01180013302320230a342f6d9cd22d200ac182178c800401a8000154bc01828187a69142100913c2101914021
 * 0291291c1e23bff67dfc20780130032800d9002020700c4829180878013008700a4aa9184888013848800004c00b3018
 * 0088088016e000008c933a08800e000357020000f40500006906000074060000034be8180068002804d1002003e00000
 * 64060000012003b0f0bc02bc0847
 */

/* The ROM compares each incremented index unsigned (bhi/bls at 0x08140FBC,
 * 0x0814101E, 0x0814105A, 0x08141132, 0x081412B8) and runs every loop
 * counter against its bound unsigned (bls at 0x08141072, 0x0814115A,
 * 0x081411FE, 0x08141286): the bounds are sizeof-derived element counts. */
#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

typedef struct TransferRecord08140EB8 {
    u8 status;
    u8 kind;
    u8 unknown_02[2];
    const void *source;
    void *destination;
    u32 control;
    u8 unknown_10[8];
    struct TransferRecord08140EB8 *next;
} TransferRecord08140EB8;

typedef struct {
    u16 *control;
    u16 *horizontal_offset;
    u16 *vertical_offset;
    u8 unknown_0c;
    u8 unknown_0d;
    u8 *tiles;
    u16 *destination;
} Display08140EB8;

typedef struct {
    const u16 *map;
    s16 duration;
    u16 unknown_06;
} Frame08140EB8;

/* The stack fills the state out to 0x6BC bytes, the task data size in
 * src/08141318.c. */
typedef struct {
    u16 current;
    u16 depth;
    u16 stack[34];
} Phases08140EB8;

typedef struct {
    u16 tiles[0x258];
    u16 scanlines[161];
    TransferRecord08140EB8 transfers[4];
    void *effect;
    u8 buffer;
    u8 frame;
    u8 scanline_dma;
    u8 unknown_66b;
    u16 unknown_66c;
    s16 timer;
    u8 faded;
    u8 unknown_671[3];
    Phases08140EB8 phases;
} State08140EB8;

typedef void (*BufferCopier08140EB8)(void *destination, const void *source,
                                     u32 size);

extern const BufferCopier08140EB8 data_0836D4BC[];
extern u16 data_03003860[];
extern Display08140EB8 data_03000E60;
extern Display08140EB8 data_03000E80;
extern const u16 data_08998B20[];
extern const u8 data_0898BA64[];
/* Three frames: the word after them, 0x083A93A4, is func_08140310's
 * address (a callback table). */
extern const Frame08140EB8 data_083A938C[3];

extern void func_08140010(void);
extern void func_08000A98(TransferRecord08140EB8 *transfer, const void *source,
                          void *destination, u16 size);
extern void func_08000B20(TransferRecord08140EB8 *transfer, u16 first,
                          void *destination, u16 size);
extern void func_08000BAC(TransferRecord08140EB8 *transfer, const void *source,
                          void *destination, u16, u16, u16, u16);
extern void func_08000D48(u32 channel, const void *source, void *destination,
                          u32 control);
extern void func_08000D90(u32 channel);
extern void *func_08147AD0(u16 first, u16 count, u16 duration);
extern u32 func_081485D4(void *effect);
extern void *func_081484CC(void *effect);

/* The text of push_phase in src/08140BAC.c (from src/080B5278.c). */
static inline void push_phase(Phases08140EB8 *phases)
{
    phases->stack[phases->depth++] = phases->current;
}

/* The text of pop_phase in src/08140BAC.c. */
static inline void pop_phase(Phases08140EB8 *phases)
{
    phases->current = phases->stack[--phases->depth];
}

u32 func_08140EB8(State08140EB8 *state, u8 skip)
{
    if (skip && state->effect == 0 && state->phases.current != 0
        && !state->faded)
        state->effect = func_08147AD0(0, 0x100, 0x20);
    if (state->effect != 0 && func_081485D4(state->effect) != 0) {
        func_081484CC(state->effect);
        state->effect = 0;
        state->faded = 1;
        if (state->scanline_dma) {
            func_08000D90(3);
            state->scanline_dma = 0;
        }
        state->phases.current = 4;
    }

    /* Each case declares its own counter: the ROM keeps the counters in
     * different registers (r1 at 0x08141060, r2 at 0x08141140 and
     * 0x081411D0, r3 at 0x0814126A). */
    switch (state->phases.current) {
    case 0: {
        s32 i;

        if (skip)
            return 0;
        func_08140010();
        data_0836D4BC[0](data_03003860, data_08998B20, 0xA0);
        /* A plain halfword store: ldr r2, =0xFFFF; adds r0, r2, #0;
         * strh r0, [r4] at 0x08140F8E-0x08140F92. */
        *data_03003860 = 0xFFFF;
        func_08000A98(&state->transfers[state->buffer], data_0898BA64,
                      data_03000E60.tiles, 0x4280);
        if (state->buffer + 1 < ARRAY_COUNT(state->transfers))
            state->buffer++;
        else
            state->buffer = 0;
        *data_03000E60.vertical_offset = 0;
        *data_03000E80.vertical_offset = 0;
        *data_03000E60.horizontal_offset = 0;
        *data_03000E80.horizontal_offset = 0;
        func_08000B20(&state->transfers[state->buffer], 0,
                      data_03000E60.destination, 0x400);
        if (state->buffer + 1 < ARRAY_COUNT(state->transfers))
            state->buffer++;
        else
            state->buffer = 0;
        func_08000B20(&state->transfers[state->buffer], 0,
                      data_03000E80.destination, 0x400);
        if (state->buffer + 1 < ARRAY_COUNT(state->transfers))
            state->buffer++;
        else
            state->buffer = 0;
        for (i = 0; i < ARRAY_COUNT(state->scanlines); i++)
            state->scanlines[i] = 0xA0;
        func_08000D48(3, state->scanlines, (void *)0x04000012, 0x20400001);
        state->scanline_dma = 1;
        state->phases.current = 1;
        break;
    }
    case 1: {
        s32 i;

        if (state->frame >= ARRAY_COUNT(data_083A938C)) {
            func_08000D90(3);
            state->scanline_dma = 0;
            if (state->effect == 0)
                state->effect = func_08147AD0(0, 0x100, 0x20);
            state->phases.current = 4;
            break;
        }
        func_08000BAC(&state->transfers[state->buffer],
                      data_083A938C[state->frame].map,
                      data_03000E60.destination, 0x1E, 0x14, 0x3C, 0x40);
        if (state->buffer + 1 < ARRAY_COUNT(state->transfers))
            state->buffer++;
        else
            state->buffer = 0;
        state->unknown_66c = 0;
        for (i = 0; i < ARRAY_COUNT(state->scanlines); i++)
            state->scanlines[i] = 0xA0 - i;
        state->timer = 0;
        push_phase(&state->phases);
        state->phases.current = 3;
        push_phase(&state->phases);
        state->phases.current = 2;
        break;
    }
    case 2: {
        s32 i;
        s16 line;

        state->timer++;
        line = state->timer * 0xA0 / data_083A938C[state->frame].duration;
        for (i = 0; i < ARRAY_COUNT(state->scanlines); i++) {
            if (i < line)
                state->scanlines[i] = 0;
            else
                state->scanlines[i] = line - i;
        }
        if (state->timer >= data_083A938C[state->frame].duration)
            pop_phase(&state->phases);
        break;
    }
    case 3: {
        s32 i;
        u16 *tile;
        const u16 *source;

        if (state->frame + 1 >= ARRAY_COUNT(data_083A938C)) {
            state->frame++;
            pop_phase(&state->phases);
            break;
        }
        /* The ROM sets the destination (adds r2, r5, #0 at 0x08141260)
         * before it looks up the map, and steps it after the counter
         * (0x0814127E-0x08141282). */
        tile = state->tiles;
        source = data_083A938C[state->frame].map;
        for (i = 0; i < ARRAY_COUNT(state->tiles); i++, tile++, source++)
            if (*source)
                *tile = *source;
        func_08000BAC(&state->transfers[state->buffer], state->tiles,
                      data_03000E80.destination, 0x1E, 0x14, 0x3C, 0x40);
        if (state->buffer + 1 < ARRAY_COUNT(state->transfers))
            state->buffer++;
        else
            state->buffer = 0;
        state->frame++;
        pop_phase(&state->phases);
        break;
    }
    case 4:
        if (state->effect == 0)
            return 0;
        break;
    }
    return 1;
}
