#include "ffta.h"

typedef struct {
    u8 *data;
} ScriptObject;

typedef struct {
    u32 unknown_00;
    u16 countdown;
} ScriptContext;

ScriptObject *func_081255C8(u8 selector);
u8 func_0801CC18(u8 x, u8 y);
void func_0801C918(s16 x, s16 y, s16 z, s16 *screen_x,
                  s16 *screen_y, s16 *depth);
u16 func_0801BA20(s16 x, s16 y, u16 value);
/* The ROM sign-extends both coordinates for this call
 * (0x0812287C-0x08122882); src/0801BB0C.c takes them as s16. */
u16 func_0801BB0C(s16 x, s16 y, u16 value);
void func_08128898(ScriptContext *context, u16 x, u16 y, u8 value);
extern const u8 g_table_083A8190[];

/* Complete target [0x081227F8, 0x081228D4): 220 bytes, 100 instructions.
 * A script command: projects the tile of the object script[1] names to the
 * screen and starts a move there, in the way script[2] says.  The ROM stores x,
 * z and y before it passes both their values and their addresses
 * (0x08122812, 0x08122822, 0x08122836). */
u32 func_081227F8(ScriptContext *context, const u8 *script)
{
    ScriptObject *object = func_081255C8(script[1]);
    s16 x;
    s16 y;
    s16 z;
    u16 screen_x;
    u16 screen_y;

    x = object->data[0xF6] * 32 + 16;
    z = object->data[0xF7] * 32 + 16;
    y = func_0801CC18(object->data[0xF6], object->data[0xF7]) * 16;
    func_0801C918(x, y, z, &x, &y, &z);
    screen_x = x - 120;
    screen_y = y - 100;
    switch (script[2]) {
    case 1:
        context->countdown = func_0801BB0C(screen_x, screen_y, script[3]);
        break;
    case 2:
        context->countdown = func_0801BA20(screen_x, screen_y, script[3]);
        break;
    case 0:
        context->countdown = func_0801BA20(screen_x, screen_y,
                                       g_table_083A8190[script[3] - 1]);
        break;
    case 3:
        func_08128898(context, screen_x, screen_y, script[3]);
        return 0x115;
    }
    return 0x114;
}
