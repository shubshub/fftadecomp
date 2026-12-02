#include "ffta.h"

typedef struct {
    u8 unknown_00[0x105];
    u8 field_105;
    u8 unknown_106;
    u8 field_107;
} Object080C13C8;

extern u32 func_0812F0CC(Object080C13C8 *object, u16 *out);
extern u8 func_080CD50C(Object080C13C8 *object);
/* Returned as a signed halfword here: the ROM sign-extends the result
 * (0x080C13FC-0x080C13FE) before the remainder. */
extern s16 func_08002804(void);

// Complete target 080C13C8..080C1436, 110 bytes.
// 30b581b0041c69466df07cfe0006050e201c0cf097f80006000e082801d1022d1bd0012d19d009482518287800280fd041f704fa00040014652181f0a5fa000400141e2804dc28780de0000005010000034821180878002804d1002003e0000007010000087801b030bc02bc0847
u8 func_080C13C8(Object080C13C8 *object)
{
    u16 local[2];
    s8 mode = func_0812F0CC(object, local);
    u8 kind = func_080CD50C(object);

    if (kind == 8 && mode == 2)
        return 0;
    if (mode == 1)
        return 0;
    if (object->field_105 != 0 && func_08002804() % 101 <= 30)
        return object->field_105;
    if (object->field_107 != 0)
        return object->field_107;
    return 0;
}
