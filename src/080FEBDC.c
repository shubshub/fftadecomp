#include "ffta.h"

/* Target: complete [0x080FEBDC, 0x080FEE60), 644 bytes including literals,
 * 288 instructions:
 * f0b54f464646c0b48bb081460f1c161c39888022520091421ed0914202dc00290bd027e181204000814279d0814242db
 * 0130814200d1f7e01ce1311cf831786808600431b8680860b118f8680860b88ab0703e2030800de1301cf830006809ad
 * 6a462632291c06abddf7acf8301cfc3000680aac6a462a326b461a33211cddf7a1f88221490070181c235b4200933c21
 * 0191311d029178310391002104914a460592291c221cd7f723fb311cf431086038880130dde030880138308000040414
 * 002c00d0d6e013480423f25e311c7c3100254b5f104900910621019102940221d7f78af882225200b1180860012112f7
 * a7fa0a484946d5f717fd92235b00f1180860301cf4300068d6f79cff348038880130aee040ba4f08a1030000dc9a9408
 * 07ac3c49201c032245f07afb0025f420801980460022b15e60190078814219d14900301d40180023c25e301c7c304018
 * 0021435e3048009006200190002002902e480321d7f748f8aa0084235b00f11889180860681c0006050e022ddad93088
 * 0130308045462868d7f7e4fb051c40460560002d6ed1822149007418206812f755fb2560301cfc30006808ac6d462235
 * 211c2a1cddf71af80022a05e0023e95e032200928a256d0072190192144a02924a46039200220123d7f770f990235b00
 * f1180860b078012811d1143d701900680c49042200924a4601921e2202920c221e23def701f994235b00f11808603888
 * 01302ee0cc9d1408a103000040ba4f08fce0390894e1390892256d0074192068d5f7b2fc206000281cd1842149007018
 * 0321d7f781f80006002813d090225200b4182068d7f780f9206000280ad194235b00f4182068dcf70bfe2060002801d1
 * 0220388000200bb018bc9846a146f0bc02bc0847
 */

typedef struct {
    s16 x;
    s16 y;
} Point080FEBDC;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *first;
    void *second;
    void *third;
    u8 unknown_10[4];
    u16 flag;
} Descriptor080FEBDC;

typedef struct {
    s16 counter;
    u8 flag;
    u8 unknown_03;
    s16 x[60];
    s16 y[60];
    void *path;
    void *first;
    void *second;
    void *third;
    void *marker;
    void *markers[3];
    void *unknown_114[3];
    void *coordinate_task;
    void *child;
    void *effect;
} Payload080FEBDC;

extern const u8 data_084FBA40[];
extern const u8 data_08149DCC[];
extern const u8 data_08949ADC[];
extern const u8 data_0839E0FC[];
extern const u8 data_0839E194[];

extern void *func_081443FC(void *destination, const void *source, u32 bytes);
extern void func_080DBDA0(void *entity, s16 *x, s16 *y, s16 *z);
extern void *func_080D62CC(void **, const Point080FEBDC *, const Point080FEBDC *,
                           s16, s16, u16, const s16 *, const s16 *, u16, void *);
extern void *func_080D5DD4(const void *, u16, s16, s16, u16, u8, u8);
extern void func_0801121C(void *, s16);
extern void *func_080D4704(const void *, void *);
extern void func_080D5C20(void *);
extern void *func_080D6530(void *);
extern void func_08011428(void *);
extern void func_080DBDC8(void *, s16 *, s16 *);
extern void *func_080D6098(s16, s16, u16, u8, u16, void **, const void *, void *);
extern void *func_080DCFE4(void *, const void *, u8, u16, u16, void *, s16);
extern void *func_080D4774(void *);
extern u8 func_080D5F24(void **, u16);
extern void *func_080D6134(void *);
extern void *func_080DBA5C(void *);

u32 func_080FEBDC(void *task, Descriptor080FEBDC *descriptor, Payload080FEBDC *payload)
{
    switch (descriptor->phase) {
    case 0:
        payload->first = descriptor->first;
        payload->second = descriptor->second;
        payload->third = descriptor->third;
        payload->flag = descriptor->flag;
        payload->counter = 62;
        break;
    case 1:
        break;
    case 0x100:
    {
        Point080FEBDC from, to;
        s16 from_z, to_z;

        func_080DBDA0(payload->first, &from.x, &from.y, &from_z);
        func_080DBDA0(payload->second, &to.x, &to.y, &to_z);
        payload->path = func_080D62CC(&payload->marker, &from, &to, -28, -28, 60,
            payload->x, payload->y, 0, task);
        descriptor->phase++;
        break;
    }
    case 0x101:
        if (--payload->counter != 0)
            break;
        payload->marker = func_080D5DD4(data_084FBA40, 2, payload->x[0], payload->y[0], 0x3a1, 6, 0);
        func_0801121C(payload->marker, 1);
        payload->child = func_080D4704(data_08949ADC, task);
        func_080D5C20(payload->path);
        payload->counter = 0;
        descriptor->phase++;
        break;
    case 0x102:
    {
        u8 steps[3];
        u8 i;
        s16 x, y;

        func_081443FC(steps, data_08149DCC, sizeof(steps));
        for (i = 0; i < 3; i++) {
            if (payload->counter == steps[i])
                payload->markers[i] = func_080D5DD4(data_084FBA40, 3,
                    payload->x[payload->counter], payload->y[payload->counter], 0x3a1, 6, 0);
        }
        payload->counter++;
        payload->path = func_080D6530(payload->path);
        if (payload->path != 0)
            break;
        func_08011428(payload->marker);
        payload->marker = 0;
        func_080DBDC8(payload->second, &x, &y);
        payload->coordinate_task = func_080D6098(x, y, 0, 1, 3, payload->unknown_114,
            data_0839E0FC, task);
        if (payload->flag == 1)
            payload->effect = func_080DCFE4(payload->third, data_0839E194, 12, 30, 4, task, 30);
        descriptor->phase++;
        break;
    }
    case 0x103:
        payload->child = func_080D4774(payload->child);
        if (payload->child != 0)
            break;
        if (!func_080D5F24(payload->markers, 3))
            break;
        payload->coordinate_task = func_080D6134(payload->coordinate_task);
        if (payload->coordinate_task != 0)
            break;
        payload->effect = func_080DBA5C(payload->effect);
        if (payload->effect == 0)
            descriptor->phase = 2;
        break;
    }
    return 0;
}
