#include "ffta.h"

/*
 * Complete target [0x08073704, 0x0807408C): 2440 bytes, 959 instructions,
 * including the literal pools.  Task callback 0 of the map screen
 * (registered by func_08070414), a state machine on *state.  Field names
 * follow src/0807411C.c (the panel flags at +0x98B), src/08073380.c and
 * src/08073254.c (motion state), src/08072B74.c (availability and grid
 * slots), src/0808BAD0.c (+0x95E) and src/08078818.c (unit records, input,
 * windows).
 */

typedef struct {
    u8 unknown_00[0x28];
    u16 flags;
    u8 unknown_2a[0xDE];
} Unit08073704;

typedef struct {
    u8 unknown_00[0x14];
    u8 selection;
    u8 unknown_15;
} Selection08073704;

typedef struct {
    u8 unknown_0000[0x80];
    Unit08073704 units[24];
    u8 unknown_1940[0x20D0 - 0x1940];
    Selection08073704 selection;
} GameState08073704;

typedef struct {
    u16 unknown_00;
    u8 flags;
    u8 status;
    u16 item;
    u16 column;
    u16 row;
    s16 x;
    s16 y;
    u8 unknown_0e[6];
} GridSlot08073704;

typedef struct {
    u8 unknown_000[0x24];
    u8 ticks;
    u8 timer;
    u16 scroll;
    u8 unknown_028[0x440 - 0x28];
    void *menu;
    u8 unknown_444[0x44D - 0x444];
    u8 field_44d;
    u8 unknown_44e;
    u8 unknown_44f;
    u8 mode;
    u8 unknown_451[2];
    u8 unknown_453;
    u8 unknown_454[0x95E - 0x454];
    u8 active : 1;
    u8 unknown_95e_1 : 1;
    u8 bits_95e_2 : 2;
    u8 unknown_95e_4 : 4;
    u8 unknown_95f[0x96C - 0x95F];
    u8 unknown_96c;
    u8 unknown_96d[3];
    u8 unknown_flag_0 : 1;
    u8 moving : 1;
    u8 unknown_flags_2 : 6;
    u8 unknown_971[0x986 - 0x971];
    u8 unknown_986;
    u8 unknown_987;
    u8 unknown_988;
    u8 unknown_989[2];
    u8 flag_0 : 1;
    u8 flag_1 : 1;
    u8 flag_2 : 1;
    u8 flag_3 : 1;
    u8 flag_4 : 1;
    u8 flag_5 : 1;
    u8 flag_6 : 2;
    u8 unknown_98c[0x994 - 0x98C];
    s16 camera_position;
    u8 unknown_996[2];
    u16 render_z;
    u8 unknown_99a[2];
    u16 unknown_99c;
    u8 unknown_99e[0x9BA - 0x99E];
    u8 availability[24];
    u8 unknown_9d2[0x1A];
    GridSlot08073704 slots[24];
    u8 unknown_bcc[0xBE4 - 0xBCC];
    u16 unknown_be4;
    u8 unknown_be6[2];
    s16 x_be8;
    s16 y_bea;
    s16 step_bec;
    s16 step_bee;
    u16 unknown_bf0;
    u16 unknown_bf2;
    u8 unknown_bf4[0xC08 - 0xBF4];
    u16 unknown_c08;
    u8 unknown_c0a[0xC1C - 0xC0A];
    u8 unknown_c1c;
    u8 unknown_c1d[0x1D09 - 0xC1D];
    u8 unknown_1d09;
    u8 unknown_1d0a[2];
    Unit08073704 *record;
} State08073704;

typedef struct {
    u8 state;
    u8 unknown_01[4];
    u8 step;
    u8 unknown_06[0x46];
} Window08073704;

typedef struct {
    u16 held;
    u16 pressed;
    u16 repeated;
} InputState;

typedef struct {
    u32 unknown_00;
    Entry *entries;
} Entries08073704;

extern State08073704 *data_03002818;
extern GameState08073704 g_state_02000000;
extern InputState data_03000000;
extern Table data_03002730;
extern Window08073704 data_030009E0[];
extern Entries08073704 data_03000E30;
extern u8 data_0200F220;
extern u8 data_0200F221;
extern u8 data_0200F222;
extern u8 data_02003CB0[];
extern const u8 data_083BB7F0[];
extern u8 data_0600AB60[];
extern u8 data_0894EAF4[];
extern u8 data_0894EB80[];

extern void func_081416DC(u16 value);
extern void func_08087B30(u8 index);
extern void func_08072B74(int preserve_selection);
/* src/0808A084.c takes nothing and returns a u8, but this caller passes
 * &unknown_96c (0x080737EC-0x080737F0) and uses the result without
 * narrowing it (0x080737FC): its declaration here differed. */
extern int func_0808A084(u8 *unused);
extern void func_08074848(void);
extern void func_0807408C(void);
extern void func_08089540(void);
extern void func_08073380(u32 value);
extern void func_080735E0(void);
extern void func_08072C78(u16 keys, int fast);
extern void func_08073254(void);
extern void func_08071378(void);
extern u32 func_0800543C(void *destination, const void *source);
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_08141540(u16 song_id);
extern void func_08141520(u16 value);
extern void func_080725B8(int clear);
extern void func_0807478C(void);
extern void func_0804C7A0(Entry *entries, u16 index);
extern void func_08072130(int selection, u8 *availability);
extern int func_0808EF90(int count);
extern int func_08071888(int all);
extern void func_08076560(void *unused, u8 *state);
extern void func_0808BAD0(u32 unused, u8 *state);
extern void func_0807411C(u8 index, u8 *phase);
extern void func_08080E00(void);
extern void func_0804C524(Entry *base, u16 index, u32 selector,
                          u8 a4, u8 a5, u32 a6, u8 a7, u32 a8,
                          u8 *row, u16 a10, u8 a11);
extern void func_080734CC(void);
extern int func_0808A604(int index, u16 mode);
extern void func_08087554(u8 period, u8 phase);
extern void func_08087160(void);
extern void func_08087300(void);
extern void func_080712D0(void);
extern void *func_08021AD0(void *owner);
extern void func_08006B5C(Table *runner);
extern void func_080748A8(void);

/* The 0x020020D0 record is reached through its address, as in
 * src/08054E14.c: 0x0807389A-0x080738A0 add 0x2050 to the unit array base and
 * read [base, #0x14]; 0x08073B2A loads 0x020020D0 and reads #0x14 and #0x15. */
#define SELECTION (&g_state_02000000.selection)

/* The panel request the ROM repeats three times: 0x08073B38-0x08073B80,
 * 0x08073BAE-0x08073BF6 and 0x08073FB2-0x08073FF8.  Case 14 passes the
 * current graphic: 0x08073FCC-0x08073FDE mask bit 5 out of the flags and
 * back in. */
#define REQUEST_PANEL(graphic)                              \
    {                                                       \
        data_03002818->flag_0 = 1;                          \
        data_03002818->flag_1 = 1;                          \
        data_03002818->flag_5 = (graphic);                  \
        data_03002818->flag_3 = ~data_03002818->flag_2;     \
    }

void func_08073704(u8 index, u8 *state)
{
    int x, y;

    if (data_03002818->ticks++ > 15)
        data_03002818->ticks = 0;

    switch (*state) {
    case 0:
        func_081416DC(0);
        /* falls through (0x080737D0 to 0x080737D4) */
    case 1:
        data_03002818->field_44d = 0;
        func_08087B30(0xFF);
        func_08072B74(0);
        data_03002818->record =
            &g_state_02000000.units[func_0808A084(&data_03002818->unknown_96c)];
        data_03002818->unknown_1d09 = data_03002818->record->flags & 0x1C;
        func_08074848();
        func_0807408C();
        func_08089540();
        func_08073380(0);
        func_080735E0();
        data_03002818->bits_95e_2 = 0;
        data_03002818->unknown_flag_0 = 1;
        data_03002818->flag_0 = 1;
        data_03002818->flag_1 = 1;
        data_03002818->flag_2 = 0;
        data_03002818->flag_3 = 1;
        data_03002818->flag_4 = 0;
        data_03002818->flag_6 = 0;
        data_03002818->flag_5 = SELECTION->selection >> 7;
        data_03002818->unknown_988 = 0xFF;
        data_03002818->timer = 15;
        func_08072C78(0xFFFF, 0);
        func_08073254();
        func_08071378();
        data_03002818->scroll = 8;
        data_0200F220 = 3;
        *state = 7;
        break;
    case 2: {
        u8 *buffer = data_02003CB0;

        func_08089540();
        func_0800543C(buffer, data_083BB7F0);
        func_0814186C(buffer, data_0600AB60, 0x1C0);
        func_08074848();
        func_0807408C();
        data_03002818->mode = 1;
        func_08072C78(0xFFFF, 1);
        data_03002818->unknown_99c = -data_03002818->camera_position;
        func_080735E0();
        data_03002818->ticks = 0;
        data_0200F220 = 3;
        *state = 0xE;
        break;
    }
    case 3:
        /* Cross-jumping merged this copy of the tail with the one closing
           the case (0x08073D48, branched to from 0x080739B0).  Written as one
           if around the whole case, the switch value would also replace the
           constant 3 at 0x08073C96, as it does at 0x080739C6. */
        if (data_03002818->moving) {
            func_08073254();
            func_08071378();
            break;
        }
        if (data_03000000.pressed & 1) {
            data_03002818->mode = 3;
            data_03002818->unknown_be4 = 0;
            data_03002818->unknown_c1c = 0;
            func_08141540(0x64);
            /* y is loaded straight into r5 and adjusted in place
               (0x080739F4, 0x080739FE, 0x08073A00). */
            y = data_03002818->slots[data_03002818->unknown_986].y;
            y -= data_03002818->camera_position;
            y += 44;
            x = data_03002818->slots[data_03002818->unknown_986].x;
            data_03002818->x_be8 = x * 8;
            data_03002818->y_bea = y * 8;
            data_03002818->unknown_bf0 = 0x400;
            data_03002818->unknown_bf2 = 0x1C0;
            data_03002818->step_bec = (0x80 - x) * 8 / 30;
            data_03002818->step_bee = (0x38 - y) * 8 / 30;
            data_03002818->unknown_453 = 8;
            func_08141520(0x9D);
            data_03002818->flag_0 = 0;
            func_080725B8(1);
            func_0807478C();
            func_0804C7A0(data_03000E30.entries, 0x18);
            data_0200F220 = 9;
            *state = 4;
            break;
        }
        if (data_03000000.pressed & 2) {
            func_08141540(0x69);
            data_0200F220 = 0xFF;
            *state = 8;
            break;
        }
        func_08072C78(data_03000000.repeated, 0);
        if (data_03002818->timer) {
            data_03002818->timer--;
        } else if (data_03002818->mode != 8) {
            if (data_03000000.pressed & 0x100) {
                func_08141540(0x9C);
                if ((SELECTION->selection & 0x7F)
                    != SELECTION->unknown_15) {
                    REQUEST_PANEL(SELECTION->selection >> 7);
                    SELECTION->selection =
                        (SELECTION->selection & 0x80)
                        | SELECTION->unknown_15;
                    func_08072130(SELECTION->selection,
                                  data_03002818->availability);
                } else {
                    SELECTION->selection ^= 0x80;
                    REQUEST_PANEL(SELECTION->selection >> 7);
                    func_08072130(SELECTION->selection,
                                  data_03002818->availability);
                }
                func_08071378();
                func_080725B8(0);
                func_08072C78(0xFFFF, 0);
                data_03002818->timer = 15;
            } else if (data_03000000.pressed & 0x200) {
                func_08141540(0x64);
                if (SELECTION->unknown_15 <= 3)
                    SELECTION->unknown_15++;
                else
                    SELECTION->unknown_15 = 0;
                func_08071378();
                func_080725B8(0);
                func_08072C78(0xFFFF, 0);
            } else if (data_03000000.pressed & 8) {
                if (func_0808EF90(6) == 0) {
                    func_08141540(0x6A);
                    break;
                }
                data_03002818->mode = 3;
                data_03002818->unknown_be4 = 0;
                y = data_03002818->slots[data_03002818->unknown_986].y;
                y -= data_03002818->camera_position;
                y += 44;
                x = data_03002818->slots[data_03002818->unknown_986].x;
                data_03002818->x_be8 = x * 8;
                data_03002818->y_bea = y * 8;
                data_03002818->unknown_bf0 = 0x400;
                data_03002818->unknown_bf2 = 0x1C0;
                data_03002818->step_bec = (0x80 - x) * 8 / 30;
                data_03002818->step_bee = (0x38 - y) * 8 / 30;
                data_03002818->unknown_453 = 8;
                func_08141520(0x9D);
                func_080725B8(1);
                data_03002818->flag_0 = 0;
                func_0807478C();
                data_0200F220 = 10;
                *state = 5;
            }
        }
        func_08073254();
        func_08071378();
        break;
    case 4:
        func_08073254();
        if (func_08071888(0)) {
            data_03002818->unknown_c08 = 0;
            data_03002818->render_z = 0;
            func_08006ADC(&data_03002730, 1, (u32)func_08076560);
            *state = data_0200F220;
        }
        break;
    case 5:
        func_08073254();
        if (func_08071888(1)) {
            func_08006ADC(&data_03002730, 1, (u32)func_0808BAD0);
            *state = data_0200F220;
        }
        break;
    case 6:
        /* The compare tree tests 6 (0x08073768) and branches to the exit. */
        break;
    case 9:
        if (data_03002730.flags[1] == 0xFD) {
            if (data_03002818->active) {
                func_08080E00();
                data_03002818->active = 0;
            }
            *state = 0xFB;
        }
        if (data_03002730.flags[1] == 0xFF)
            *state = 2;
        break;
    case 10:
        if (data_03002730.flags[1] == 0xFF) {
            func_0804C524(data_03000E30.entries, 25, 0, 0, 0, 0, 3,
                          (u32)data_0894EAF4, data_0894EB80, 0x1B0, 0);
            *state = 2;
        }
        break;
    case 11:
        if (data_03002818->mode == 8) {
            func_080734CC();
            data_030009E0[3].step = 1;
            func_0808A604(3, 11);
            *state = 12;
        }
        break;
    case 12:
        if (data_03000000.pressed & 1) {
            data_0200F222 = 3;
            /* Indexed through data_0200F222: adds #0xE4, then [r0, #5]
               (0x08073EB4-0x08073EB8), where case 11 adds #0xE9. */
            data_030009E0[data_0200F222].step = 1;
            func_0808A604(data_0200F222, 12);
            data_0200F220 = 3;
            *state = 13;
        }
        break;
    case 7:
        data_03002818->timer = (data_03002818->timer + 1) % 240;
        if (--data_03002818->scroll == 0) {
            *state = data_0200F220;
            data_0200F220 = data_0200F221;
        }
        func_08087554(8, data_03002818->scroll);
        break;
    case 8:
        data_03002818->timer = (data_03002818->timer + 1) % 240;
        if (++data_03002818->scroll == 8) {
            if (data_03002818->active) {
                func_08080E00();
                data_03002818->active = 0;
            }
            *state = data_0200F220;
            data_0200F220 = data_0200F221;
        }
        func_08087554(8, data_03002818->scroll);
        break;
    case 13:
        if (data_030009E0[data_0200F222].state == 0)
            *state = data_0200F220;
        break;
    case 14:
        func_08073254();
        if (data_03002818->ticks++ > 10) {
            REQUEST_PANEL(data_03002818->flag_5);
            data_03002818->unknown_flag_0 = 1;
            func_080725B8(0);
            *state = data_0200F220;
        }
        break;
    case 0xFD:
        if (data_03002818->unknown_96c != 0xFF)
            break;
        /* falls through (0x0807402A to 0x0807402C) */
    case 0xFB:
        func_08006ADC(&data_03002730, 4, (u32)func_0807411C);
        func_08087160();
        func_08087300();
        func_080712D0();
        *state = 1;
        break;
    case 0xFF:
        func_08021AD0(data_03002818->menu);
        func_080748A8();
        func_08006B5C(&data_03002730);
        data_03002818->unknown_44f = 0xFF;
        break;
    }
}
