#include "ffta.h"

/* Target: complete [0x080E6B10, 0x080E6D54), 580 bytes including literals,
 * 256 instructions:
 * f0b5474680b48cb080460f1c161c3c8880256d00ac421ed0ac4202dc002c0cd002e181204000844200d19de0844242db
 * 0130844200d1e3e0f6e0b88a30707868f6f7b8fc311cfc310860b868f6f7b2fc71190860e8e0301cfc3000680aad6a46
 * 2a32291c06abf5f713f9301900680bac6a462e326b461a33211cf5f709f98221490070181c235b4200933c210191b11d
 * 0291783103910021049142460592291c221ceff78bfb311cf83108603e20b08038880130b7e00423f45eb188002c00d0
 * b7e010480625725f311c7e3100254b5f0d4900910621019102940221eff7f2f882225200b118086001212af70ffb3078
 * 00280dd105484146edf77cfd8a235b00f1180ce040ba4f08e20300006497940814484146edf76efd8a256d0071190860
 * 802149007018006807ac6d461e3508ab211c2a1cf5f7acf8208878380004001429886039090409143c2234f757ff301c
 * f8300068eef7dcff002070803888013061e0000084a3940809ac2249201c03225df0bcfb0025f822921990460223f15e
 * 60190078814219d14900b01d40180023c25e301c7e3040180021435e16480090062001900020029014480321eff78af8
 * aa0084235b00f11889180860681c0006050e022ddad970880130708045462868eff726fc051c40460560002d24d18221
 * 4900741820682af797fb25603888013019e00000a09c1408e203000040ba4f0884225200b0180321eff704f900060028
 * 0ad08a235b00f4182068edf723fd2060002801d1022038800425705fb188002801d0481eb08000200cb008bc9846f0bc
 * 02bc0847
 */
typedef struct {
    u16 state;
    u16 unknown_02;
    void *source;
    void *target;
    u8 unknown_0C[8];
    u16 variant;
} Command080E6B10;

typedef struct {
    u8 variant;
    u8 unknown_01;
    s16 step;
    s16 timer;
    s16 xs[60];
    s16 ys[60];
    u8 unknown_F6[2];
    void *path;
    void *source;
    void *target;
    void *beam;
    void *sparks[3];
    void *overlay;
} Work080E6B10;

typedef struct {
    s16 x;
    s16 y;
} Point080E6B10;

extern const u8 data_084FBA40[];
extern const u8 data_08949764[];
extern const u8 data_0894A384[];
extern const u8 data_08149CA0[];

extern void *func_080DD4C4(void *object);
extern void func_080DBDA0(void *entity, s16 *x, s16 *y, s16 *z);
extern void *func_080D62CC(void **object, const Point080E6B10 *from,
                           const Point080E6B10 *to, s16 start_offset,
                           s16 end_offset, u16 count, const s16 *xs,
                           const s16 *ys, u16 behavior, void *parent);
extern void *func_080D5DD4(const void *header, u16 index, s16 x, s16 y,
                           u16 height, u8 mode, u8 palette);
extern void func_0801121C(void *object, s16 value);
extern void *func_080D4704(const void *descriptor, void *parent);
extern u16 func_0801BB0C(s16 x, s16 y, u16 duration);
extern void func_080D5C20(void *path);
extern void *func_080D6530(void *path);
extern void func_08011428(void *object);
extern u8 func_080D5F24(void **objects, u16 count);
extern void *func_080D4774(void *overlay);
extern void *func_081443FC(void *destination, const void *source, u32 bytes);

u32 func_080E6B10(void *parent, Command080E6B10 *command,
                  Work080E6B10 *work)
{
    switch (command->state) {
    case 0:
        work->variant = command->variant;
        work->source = func_080DD4C4(command->source);
        work->target = func_080DD4C4(command->target);
        break;
    case 1:
        break;
    case 0x100: {
        Point080E6B10 from;
        Point080E6B10 to;
        s16 from_z;
        s16 to_z;

        func_080DBDA0(work->source, &from.x, &from.y, &from_z);
        func_080DBDA0(work->target, &to.x, &to.y, &to_z);
        work->path = func_080D62CC(&work->beam, &from, &to, -28, -28, 0x3C,
                                   work->xs, work->ys, 0, parent);
        work->timer = 0x3E;
        command->state++;
        break;
    }
    case 0x101: {
        s16 x;
        s16 y;
        s16 z;

        if (work->timer != 0)
            break;
        work->beam = func_080D5DD4(data_084FBA40, 2, work->xs[0], work->ys[0],
                                   0x3E2, 6, 0);
        func_0801121C(work->beam, 1);
        if (work->variant == 0)
            work->overlay = func_080D4704(data_08949764, parent);
        else
            work->overlay = func_080D4704(data_0894A384, parent);
        func_080DBDA0(work->target, &x, &y, &z);
        func_0801BB0C(x - 0x78, y - 0x60, 0x3C);
        func_080D5C20(work->path);
        work->step = 0;
        command->state++;
        break;
    }
    case 0x102: {
        u8 steps[3];
        u8 i;

        func_081443FC(steps, data_08149CA0, sizeof(steps));
        for (i = 0; i <= 2; i++) {
            if (work->step == steps[i])
                work->sparks[i] = func_080D5DD4(data_084FBA40, 3,
                                                work->xs[work->step],
                                                work->ys[work->step],
                                                0x3E2, 6, 0);
        }
        work->step++;
        work->path = func_080D6530(work->path);
        if (work->path == 0) {
            func_08011428(work->beam);
            work->beam = 0;
            command->state++;
        }
        break;
    }
    case 0x103:
        if (func_080D5F24(work->sparks, 3)) {
            work->overlay = func_080D4774(work->overlay);
            if (work->overlay == 0)
                command->state = 2;
        }
        break;
    }
    if (work->timer != 0)
        work->timer--;
    return 0;
}
