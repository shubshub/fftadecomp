#include "ffta.h"

/* Complete [0x0809D7E4, 0x0809D844): 96 bytes, 42 instructions.
 * 70b54e46454660b481b080468946151c1e1c2d042d0c3604360c0f480f4c0268
 * 201c3021a4f020fd4046206248466062258566856d4602356846291c80f766ff
 * 6846008820802888608001b018bc9846a14670bc01bc0047
 * pool: b8d43608 40f70002 */

typedef struct {
    s16 x;
    s16 y;
    u8 unknown_04[0x1C];
    void *target;
    s32 unknown_24;
    s16 offset_x;
    s16 offset_y;
    u8 unknown_2C[4];
} State0809D7E4;

typedef void (*BufferInitializer0809D7E4)(void *destination, u32 size);

extern BufferInitializer0809D7E4 const g_callbacks_0836D4B8[];
extern State0809D7E4 data_0200F740;
extern void func_0801E6F0(u16 *first, u16 *second);

void func_0809D7E4(void *target, s32 value, s16 offset_x, s16 offset_y)
{
    u16 x;
    u16 y;

    g_callbacks_0836D4B8[0](&data_0200F740, sizeof(data_0200F740));
    data_0200F740.target = target;
    data_0200F740.unknown_24 = value;
    data_0200F740.offset_x = offset_x;
    data_0200F740.offset_y = offset_y;
    func_0801E6F0(&x, &y);
    data_0200F740.x = x;
    data_0200F740.y = y;
}
