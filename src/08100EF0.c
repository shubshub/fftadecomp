#include "ffta.h"

/* Target: complete [0x08100EF0, 0x08101410), 1312 bytes including literals,
 * 592 instructions. func_08101410 starts it as a child task (0x90-byte payload):
 * f0b557464e464546e0b48fb00a900b91171c098881204000814200d1fae0814210dc012900d172e2012902dc002925d0
 * 6de280204000814249d00130814200d1bce064e20748814200d1a5e181420bdc0238814200d101e10130814200d11de1
 * 55e200000501000083204000814200d1fae10130814200d146e248e23d1c84350b99486828608868b860888a38732868
 * dcf77cfa391c74313c1c76343b1c7833221cdaf7e3fe20883030002620802868391c7c313a1c7e323b1c8033d7f7e6fd
 * 2868dcf769fab880b86806701fe2b8883e1c74360023f25e3d1c76350023e95e88463c1c78340023e15e009130490191
 * 082102910a99039102214346d4f7f4ff386101210ff746fc3869002110f7aef83869012110f778f83869012110f76cf9
 * 38690ff7ebff0c90002290460d962e1c251c1423db199a467137b9460c9908680d9a0023d15e00910022b15e01910023
 * e95e029117490391082104918621059100210022022310f777f941468c0054442060002110f77af82068012110f79cf8
 * 2068012110f740f82068012110f734f94a464244084943465800401800881070404601300006000e80460228c6d96ee0
 * a07b0106dd03000058eb3908391c7431134b381c76300288d0321204088810430690381c783002880798184010430790
 * 381c1030002300933a1c20320192029303930a9a049206aa2423d5f7cbf8391c883108600b9b1888013018807fe10000
 * 0000ffff3c1c88342068d5f75df90006a046002800d172e100240b4d41460868a10014317918620052191288d5f736fa
 * 601c0006040e022cf0d9b968012008700b9a1088013059e158eb3908b8680078022800d053e1381c88300068d4f760fd
 * 386901210ff7faff07480a9b0093012104220023def70afe391c8c3108600b9d2888013028803ae148eb3908391c7031
 * 0878013008703869802464000b781b071b0c211c221c10f791f800251420c01982467121c91989468822d21990464b46
 * 5919087801300870a800504400680b781b071b0c211c221c10f778f8681c0006050e022debd945462868d5f7a1f9051c
 * 40460560002d00d001e1381c84300068d7f768fdb968032008707c21c9198a461c4a7e23db1999461e88311cd0310904
 * 5346188808430890381c8030018808ac60681040084360601823387b002804d0301c4030494608801423381c10300095
 * 391c20310191029503950a9a0492211c5246d5f70ff84346186038690025615f0223e25e0425635f0ff7acfa1e207880
 * b5e000000000ffff7888002805d0013878800004002800d0b1e0d7f757fc0006050e002d00d0aae03c1c88342068d5f7
 * 8bf80006a046002800d1a0e0381c70300570386980246400211c221c00230ff7fdff00261422d21992467123db199946
 * 3d1c8c350e9541460868b500291c14317918174a7400a4182288d5f74ff94a46911920880870554428680b781b071b0c
 * 802149000a1c0ff7d9ff701c0006060e022ee0d943461868d4f77afc386901210ff714ff07480a9d0095012104220023
 * def724fd0e9908600b9a1088013055e05eeb390848eb3908391c70310878013008703869802464000b781b071b0c211c
 * 221c0ff7abff00251423db199a467120c01981468821c91988464a465119087801300870a800504400680b781b071b0c
 * 211c221c0ff792ff681c0006050e022debd9b8680078042809d043461868d5f75bf80006002802d0b968042008704546
 * 2868d5f7adf8041c2c60002c0fd1386910f722f83c6150460321d4f7c3fd0b9908880130088002e002200b9a10800020
 * 0fb038bc9846a146aa46f0bc02bc0847
 */

/* agbcc rounds this to 8 bytes (end sits at +0x7C, after start at +0x74),
 * the size of the Position union func_080D6284 takes (src/080D6284.c). */
typedef struct {
    s16 x, y, z;
} Position08100EF0;

typedef struct {
    u16 phase;
    u16 unknown_02;
    void *actor;
    u8 *status;
    u8 unknown_0c[8];
    u16 flag;
    u8 unknown_16[6];
} Descriptor08100EF0;

typedef struct {
    u16 unknown_00;
    u16 countdown;
    u16 palette;
    u8 unknown_06[2];
    u8 *status;
    u8 flag;
    u8 unknown_0d[3];
    void *sprite;
    void *trails[3];
    s16 y_curve[40];
    u8 angle;
    u8 trail_angles[3];
    Position08100EF0 start;
    Position08100EF0 end;
    void *actor;
    void *motion;
    void *record;
} Payload08100EF0;

extern u8 data_06017BA0[];
extern const u8 data_0839EB48[];
/* Not const: the ROM reads data_0839EB5E[i] again at 0x08101302, after the
 * call at 0x081012FA that already took it as an argument (const is 19 bytes
 * off).  data_0839EB58 compiles the same either way; the two tables are
 * declared alike. */
extern u16 data_0839EB58[];
extern u16 data_0839EB5E[];

/* Where these views differ from the merged definitions, the ROM decides:
 * x, y and z are sign-extended for func_080D5FD8 (ldrsh at
 * 0x08100FC6-0x08100FD8; u16 is 1072 bytes off) and func_080107D4 (ldrsh at
 * 0x0810126E-0x08101276; u16 is 769 bytes off); the results of
 * func_080D63C8 and func_080D6478 are narrowed to u8 (lsls #24 at 0x0810110E,
 * 0x081012B2, 0x081013C2; u32 is 212 and 90 bytes off); the angle passed to
 * func_080112CC is zero-extended (lsrs #16 at 0x081011A0; s16 is 5 bytes
 * off).  Each callee compiles the same retyped to these views. */
extern void *func_080DD47C(void *);
extern void func_080D8B7C(void *, s16 *, s16 *, s16 *);
extern u16 func_080DD488(void *);
extern void *func_080D5FD8(u16, u8, s16, s16, s16, u32, u8, void *);
extern void func_08010884(void *, u8);
extern void func_0801115C(void *, u8);
extern void func_080110F8(void *, u8);
extern void func_080112E8(void *, u8);
extern void **func_08010FEC(void *);
extern void *func_08011348(void *, u32, u16, u8, s16, s16, s16, s16, s16, u16);
extern void func_080111A8(void *, u8);
extern void *func_080D6284(void **, Position08100EF0 *, Position08100EF0 *,
                           u16, s16 *, s16 *, s16 *, u16, void *);
extern u8 func_080D63C8(void *);
extern void func_080D659C(void *, const void *, u16);
extern void func_080D5C20(void *);
extern void *func_080DFD8C(const void *, u8, u16, u16, void *);
extern void func_080112CC(void *, s16, s16, u16);
extern void *func_080D6530(void *);
extern void func_080D8CD4(void *);
extern void func_080107D4(void *, s16, s16, s16);
extern u8 func_080D8B4C(void);
extern u8 func_080D6478(void *);
extern void func_08011428(void *);
extern void func_080D5F74(void **, u16);

u32 func_08100EF0(void *task, Descriptor08100EF0 *descriptor,
                  Payload08100EF0 *payload)
{
    switch (descriptor->phase) {
    case 0:
        payload->actor = descriptor->actor;
        payload->status = descriptor->status;
        payload->flag = descriptor->flag;
        func_080DBD5C(func_080DD47C(payload->actor), &payload->start.x,
                      &payload->start.y, &payload->start.z);
        payload->start.y += 0x30;
        func_080D8B7C(payload->actor, &payload->end.x, &payload->end.y,
                      &payload->end.z);
        payload->palette = func_080DD488(payload->actor);
        *payload->status = 0;
        break;
    case 1:
        break;
    case 0x100:
    {
        void **resource;
        u8 i;

        payload->sprite = func_080D5FD8(payload->palette, 2, payload->start.x,
                                        payload->start.y, payload->start.z,
                                        (u32)data_06017BA0, 8, task);
        func_08010884(payload->sprite, 1);
        func_0801115C(payload->sprite, 0);
        func_080110F8(payload->sprite, 1);
        func_080112E8(payload->sprite, 1);
        resource = func_08010FEC(payload->sprite);
        for (i = 0; i < 3; i++) {
            payload->trails[i] = func_08011348(*resource, 0, 0, 2,
                payload->start.x, payload->start.y, payload->start.z,
                0x3DD, 8, 0x86);
            func_0801115C(payload->trails[i], 0);
            func_080111A8(payload->trails[i], 1);
            func_080110F8(payload->trails[i], 1);
            func_080112E8(payload->trails[i], 1);
            payload->trail_angles[i] = data_0839EB58[i];
        }
        descriptor->phase++;
        break;
    }
    case 0x101:
    {
        Position08100EF0 target;

        target.x = payload->start.x;
        target.y = payload->start.y + 0xD0;
        target.z = payload->start.z;
        payload->motion = func_080D6284(&payload->sprite, &payload->start,
                                        &target, 0x24, 0, payload->y_curve,
                                        0, 0, task);
        descriptor->phase++;
        break;
    }
    case 0x102:
    {
        u8 i;

        if (!func_080D63C8(payload->motion))
            break;
        for (i = 0; i < 3; i++)
            func_080D659C(payload->motion, &payload->trails[i],
                          data_0839EB58[i]);
        *payload->status = 1;
        descriptor->phase++;
        break;
    }
    case 0x103:
        if (*payload->status != 2)
            break;
        func_080D5C20(payload->motion);
        func_0801115C(payload->sprite, 1);
        payload->record = func_080DFD8C(data_0839EB48, 1, 4, 0, task);
        descriptor->phase++;
        break;
    case 0x104:
    {
        Position08100EF0 source;
        u16 delay;
        u8 i;

        payload->angle++;
        func_080112CC(payload->sprite, 0x100, 0x100, payload->angle << 12);
        for (i = 0; i < 3; i++) {
            payload->trail_angles[i]++;
            func_080112CC(payload->trails[i], 0x100, 0x100,
                          payload->trail_angles[i] << 12);
        }
        payload->motion = func_080D6530(payload->motion);
        if (payload->motion)
            break;
        func_080D8CD4(payload->actor);
        *payload->status = 3;
        source.x = payload->end.x;
        source.y = payload->end.y + 0xD0;
        source.z = payload->end.z;
        delay = 0x18;
        if (payload->flag) {
            payload->end.y += 0x40;
            delay = 0x14;
        }
        payload->motion = func_080D6284(&payload->sprite, &source,
                                        &payload->end, delay, 0,
                                        payload->y_curve, 0, 0, task);
        func_080107D4(payload->sprite, source.x, source.y, source.z);
        payload->countdown = 0x1E;
        descriptor->phase++;
        break;
    }
    case 0x105:
    {
        u8 i;

        if (payload->countdown != 0) {
            payload->countdown--;
            if (payload->countdown != 0)
                break;
        }
        if (func_080D8B4C())
            break;
        if (!func_080D63C8(payload->motion))
            break;
        payload->angle = 0;
        func_080112CC(payload->sprite, 0x100, 0x100, 0);
        for (i = 0; i < 3; i++) {
            func_080D659C(payload->motion, &payload->trails[i],
                          data_0839EB5E[i]);
            payload->trail_angles[i] = data_0839EB5E[i];
            func_080112CC(payload->trails[i], 0x100, 0x100,
                          payload->trail_angles[i] << 12);
        }
        func_080D5C20(payload->motion);
        func_0801115C(payload->sprite, 1);
        payload->record = func_080DFD8C(data_0839EB48, 1, 4, 0, task);
        descriptor->phase++;
        break;
    }
    case 0x106:
    {
        u8 i;

        payload->angle++;
        func_080112CC(payload->sprite, 0x100, 0x100, payload->angle << 12);
        for (i = 0; i < 3; i++) {
            payload->trail_angles[i]++;
            func_080112CC(payload->trails[i], 0x100, 0x100,
                          payload->trail_angles[i] << 12);
        }
        if (*payload->status != 4 && func_080D6478(payload->motion))
            *payload->status = 4;
        payload->motion = func_080D6530(payload->motion);
        if (payload->motion == 0) {
            func_08011428(payload->sprite);
            payload->sprite = 0;
            func_080D5F74(payload->trails, 3);
            descriptor->phase++;
        }
        break;
    }
    case 0x107:
        descriptor->phase = 2;
        break;
    }
    return 0;
}
