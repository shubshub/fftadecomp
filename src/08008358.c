#include "ffta.h"

/* Complete [0x08008358, 0x08008480): 296 bytes, 139 instructions.
   One step of sampling the 16.16 fixed-point cubic spline of func_08007F9C
   (src/08007F9C.c) over the parameter range that func_080082EC
   (src/080082EC.c) sets up.  The double parameter is the agbcc runtime
   __floatsidf, __muldf3, __adddf3 and __fixdfdi (func_08142750); the s64
   products are __muldi3 (func_08142A20) and the stored samples __floatdidf
   (func_081428E4).
   The segment advances at most once per step, so a step may cross at most
   one node.  Nothing in this ROM calls the function: no BL, branch or
   pointer word reaches it. */

typedef signed long long s64;

typedef struct {
    s64 position;
    s64 value;
    s64 linear;
    s64 quadratic;
    s64 cubic;
    s64 curvature;
    s64 lower;
    s64 upper;
    s64 right_hand_side;
    s64 diagonal;
} SplineNode;

typedef struct InterpolationState {
    double *horizontal;
    double *vertical;
    s32 step;
    s32 segment;
    s32 count;
    s32 steps;
    double start;
    double end;
    double increment;
} InterpolationState;

s32 func_08008358(const SplineNode *nodes, InterpolationState *state)
{
    s64 position;
    s64 offset;

    if (state->step >= state->steps)
        return 0;

    position = state->start + state->increment * state->step;
    state->horizontal[state->step] = position >> 16;
    if (position >= nodes[state->segment + 1].position)
        state->segment++;

    offset = position - nodes[state->segment].position;
    /* The Horner evaluation is this one statement: the store address
       vertical + step * 8 is formed at 0x080083E4-0x080083F0, before the
       first __muldi3 at 0x080083FA (split through an s64 temporary, 279
       bytes differ). */
    state->vertical[state->step] =
        ((((((nodes[state->segment].cubic * offset >> 16)
             + nodes[state->segment].quadratic) * offset >> 16)
           + nodes[state->segment].linear) * offset >> 16)
         + nodes[state->segment].value) >> 16;

    /* The same test as on entry: the bge at 0x0800846A reaches the
       movs r0, #0 at 0x08008470 that the entry test branches to
       (`return state->step < state->steps;` differs in 255 bytes). */
    state->step++;
    if (state->step >= state->steps)
        return 0;
    return 1;
}
