#include "ffta.h"

/* Complete target: [0x0803197C, 0x08034C94), 13080 bytes, 4869 instructions,
 * plus 20 bytes of local-array initialisers this function placed in .rodata at
 * 0x08149998 (case 0x1F) and 0x081499A2 (case 0x24).
 * The per-frame state machine of the world map: one jump table on
 * *state (0x080319A4, 256 entries), then the common tail at 0x08034C62. */

/* The 6-byte action record (src/080445DC.c, src/080D0F74.c). */
typedef struct {
    u8 category : 3;
    u8 unknown_03 : 1;
    u8 mode : 2;
    u16 type : 4;
    u8 unknown_0a : 5;
    u8 disabled : 1;
    u8 selection : 5;
    u8 primary : 1;
    u8 secondary : 1;
    u8 resource : 8;
    u8 unknown_1f : 1;
    u16 id : 9;
    u16 unknown_29 : 7;
} __attribute__((packed)) ActionEntry;

typedef struct {
    u8 unknown_00;
    u8 flags;
    u8 unknown_02;
    u8 record;
    u8 unknown_04[8];
} MapEntry;

typedef struct {
    u8 unknown_000[0xB0];
    MapEntry map[31];
    ActionEntry entries[5];
} ActionCollection;

typedef union {
    u8 raw;
    struct {
        u8 state : 3;
        u8 marked : 1;
        u8 pressed : 1;
        u8 ready : 1;
        u8 open : 1;
        u8 pending : 1;
    } __attribute__((packed)) bits;
} __attribute__((packed)) PanelState;

typedef struct {
    union {
        u8 raw[4];
        struct {
            u32 enabled : 1;
            u32 locked : 1;
            u32 position : 3;
            u32 highlight : 1;
            u32 visible : 1;
            u32 mode : 2;
            u32 closing : 1;
            u32 unknown_0a : 6;
            u32 unknown_10 : 8;
            u32 frame : 8;
        } bits;
    } flags;
    u8 unknown_04[2];
    u16 x;
    u16 y;
    u8 unknown_0a[7];
    u8 busy;
    u8 field_12;
    u8 flag_13_0 : 1;
    u8 flag_13_1 : 1;
    u8 unknown_13_2 : 6;
    u16 field_14;
    u16 field_16;
    u8 field_18;
    u8 field_19;
    u8 field_1a;
    u8 field_1b;
    u8 field_1c;
    u8 field_1d;
    u8 unknown_1e[2];
    u16 field_20;
    u16 field_22;
    u8 unknown_24[0x42];
    u8 cursor;
    u8 reason;
    u8 unknown_68[4];
    u8 choices[0x1F];
    u8 field_8b;
    u8 field_8c;
    u8 unknown_8d;
    PanelState state;
    u8 flag_8f_0 : 1;
    u8 unknown_8f_1 : 7;
    u8 unknown_90[0x14];
    u16 field_a4;
    u16 field_a6;
    u8 field_a8;
    u8 field_a9;
    u8 field_aa;
    u8 unknown_ab;
    u8 field_ac;
    u8 field_ad;
    u8 field_ae;
} Panel;

typedef struct {
    u16 active : 1;
    u16 pending : 1;
    u16 changed : 1;
    u16 mode : 3;
    u16 type : 4;
    u16 available : 1;
    u16 blink : 2;
    u16 hidden : 1;
    u16 unknown_0e : 2;
    u8 unknown_02;
    u8 slot;
    u8 unknown_04;
    u8 resource;
    u8 unknown_06[0x24];
    u16 x;
    u8 unknown_2c[5];
    u8 frame : 4;
    u8 next : 4;
    u8 unknown_32[2];
} MenuEntry;

typedef struct {
    u16 unknown_00;
    u8 result;
    u8 state;
    u8 unknown_04[0xC8];
} MenuSlot;

typedef struct {
    ActionCollection *actions;
    Panel *panel;
    u8 unknown_008[0x78];
    u8 field_80;
    u8 result;
    u8 unknown_082[2];
    u8 field_84;
    u8 unknown_085[0x18];
    u8 field_9d;
    u16 timer;
    u16 palette[0x100];
    u8 unknown_2a0[0x215];
    u8 field_4b5;
    u8 unknown_4b6[0x1BE];
    u8 field_674;
    u8 unknown_675[0x0F];
    u8 field_684;
    u8 field_685;
    u8 field_686;
    u8 field_687;
    u8 field_688;
    u8 unknown_689[0x12B];
    u8 counter;
    u8 unknown_7b5[3];
    MenuEntry entries[6];
    u8 unknown_8f0[0x20];
    u8 field_910;
    u8 unknown_911[0x73];
    MenuSlot slots[2];
    u8 unknown_b1c[0xEC];
    void *field_c08;
    u8 unknown_c0c[0x331];
    u8 modes[3];
} MenuState;

typedef struct {
    u8 mode : 3;
    u8 active : 1;
    u8 next : 3;
    u8 unknown : 1;
} __attribute__((packed)) AnimationFlags;

typedef struct {
    u8 unknown_00[0x9A];
    AnimationFlags first;
    u8 unknown_9B[0x4B];
    AnimationFlags second;
} AnimationState;

typedef struct {
    u8 unknown_0000[0x2E34];
    ActionEntry records[5];
    u8 unknown_2E52[2];
    u8 selection : 5;
    u8 unknown_2E54_high : 3;
    u8 unknown_2E55[3];
    u8 flag_2E58_0 : 1;
    u8 flag_2E58_1 : 1;
    u8 unknown_2E58_2 : 6;
    u8 unknown_2E59[0x167];
    u8 unknown_2FC0_0 : 1;
    u8 speed : 2;
    u8 unknown_2FC0_3 : 5;
    u8 unknown_2FC1[0xC67];
    u16 field_3c28;
    u8 field_3c2a;
    u8 field_3c2b;
} GameState;

typedef struct {
    u16 count;
    u16 unknown_02;
    void *entries;
} EntryList;

typedef struct {
    u8 unknown_00[0x45];
    u8 kind;
} __attribute__((packed)) ItemMetadata;

typedef struct {
    u8 unknown_00[6];
    u8 group;
    u8 unknown_07[5];
} ItemClass;

typedef struct {
    u8 unknown_00;
    u8 consumable : 1;
    u8 unknown_09 : 7;
    u8 unknown_02;
    u8 unknown_18 : 5;
    u8 effect : 7;
    u8 unknown_24 : 4;
    u8 unknown_05[8];
    u8 unknown_68 : 2;
    u8 type : 2;
    u8 unknown_6c : 4;
    u8 unknown_0e[0x0D];
} __attribute__((packed)) ItemGroup;

extern MenuState *g_state_03002810;
extern GameState g_state_02000000;
extern AnimationState data_030009E0;
extern EntryList data_03000E30;
extern Table data_03002720;
extern u8 *data_03002740[];
extern u16 data_03000000[];
extern u16 data_03003860[];
extern u8 data_030027A4;
extern u8 data_03000ED0[];
extern u8 data_02003CB0[];
extern u8 data_03000990[];
extern u8 data_030008B0[];
extern u8 data_060124C0[];
extern const u16 data_0839191C[];
extern const ItemMetadata g_table_0855AE4C[];
extern const ItemClass g_table_08563A70[];
extern const ItemGroup g_table_08564670[];
extern u8 data_0201F460;
extern u8 data_0201F461;
extern u8 data_0201F462;
extern u8 data_0201F463;
extern u8 data_0201F464;
extern const u8 data_0895030C[];
extern const u8 data_089511F8[];
extern const u8 data_083AEC28[];

extern void func_0804C834(void *entries, s32 count);
extern void func_080318E8(void);
extern void func_08035844(u32 mode);
extern void func_0804C4D4(void *base, u16 index, u16 selector, u8 x, u8 y, u8 mode, u8 delay,
                          const u8 *graphics, const u8 *layout, u16 attributes);
extern void func_08038324(void);
extern void func_08045390(u8 index);
extern void func_080376F4(u8 index, u8 state);
extern void func_08035C48(void);
extern void func_08035D00(s32 refresh);
extern void func_08035E04(void);
extern void func_08034E88(void);
extern void func_0804C044(void);
extern void func_080447B4(void);
extern void func_08044038(void);
extern void func_08037428(void);
extern void func_08038B58(void);
extern u32 func_08044158(u32 mode);
extern u16 func_081417E8(void);
extern void func_081416DC(u16 value);
extern void func_080359E4(s32 index, u8 value);
extern void func_0804413C(void);
extern void func_08031658(void);
extern void func_08031674(void);
extern u32 func_080D1A18(u8 *kind_out);
extern void func_08141540(u16 song_id);
extern void func_08141520(u16 sound);
extern void func_08141570(s32 player_id, u16 song_id);
extern void func_08141748(u16 interval);
extern void func_08031708(u8 value);
extern void func_08031714(void);
extern void func_08019A8C(void *context, u16 value, void *first, void *second);
extern void func_080358B0(u32 enabled);
extern void func_0801174C(void *window, u8 kind, u16 selection, void *first, void *second,
                          u16 a5, u16 a6, u8 a7, u8 a8, u16 a9);
extern void func_08013428(s16 value);
extern void func_08008818(void *state, void *first, void *second, u16 row, s32 setting);
extern u8 func_08008880(void);
extern void func_080314C8(u32 update);
extern void func_08009920(u8 mode);
extern void func_0803591C(u32 enabled, u16 choice);
/* Both arguments are used unnarrowed: the callee keeps r0 and r1 as they come
 * (0x0803A964, 0x0803A966). */
extern void func_0803A958(u32 index, u32 mode);
extern u32 func_0800543C(void *destination, const u8 *source);
extern void func_0814186C(const void *source, void *destination, u32 control);
extern void func_08036CA8(void);
extern void func_0804C7A0(void *entries, u16 index);
extern s32 func_080376AC(u8 start);
extern void func_080D2E6C(ActionEntry *entry);
extern void func_0804409C(void);
extern void func_080D0F74(ActionEntry *entry);
extern void *func_080D2DE0(u16 id);
extern void func_080D1E70(void *item, u16 enabled);
extern void func_080D2EB4(ActionEntry *entry, u16 enabled);
extern u32 func_08030044(u32 index, u32 value_03, u8 value_01);
extern void func_08038B2C(void);
extern void func_08038B00(void);
extern u16 func_08011860(void);
extern void func_08013364(void);
extern s8 func_08013380(void);
extern void func_080C9574(u16 bit_index, u16 enabled);
extern u8 func_080C9540(u16 bit_index);
extern u32 func_08035A20(u8 index);
extern u32 func_08035A44(u8 index);
extern u8 func_08036330(u8 selector);
extern void func_0800A040(const ItemClass *record);
extern void func_0801339C(u16 value);
extern void func_08013404(void (*first)(void), void (*second)(void));
extern void func_080318D0(void);
extern void func_080318DC(void);
extern void func_0804BDDC(u8 period, u8 phase);
extern void func_08003398(void);
extern void func_08031978(void);
extern void func_080365B8(void);
extern void func_08036D44(void);
extern void func_0803701C(u32 animate);

/* The selected choice, kept 1-based in the panel. */
#define CHOICE() ((g_state_03002810->panel->field_8c - 1) & 0x7F)

/* The SDK's CpuFill16, as in src/0804AA20.c but with a plain tmp. */
#define CpuFill16(value, dest, size)                                      \
{                                                                         \
    u16 tmp = (value);                                                    \
    func_0814186C((void *)&tmp, (dest),                                   \
        0x01000000 | ((size) / (16 / 8) & 0x1FFFFF));                     \
}

void func_0803197C(void *unused, u8 *state)
{
    s32 i;
    s32 j;
    u8 index;
    u8 kind;
    u32 result;
    u32 found;
    const ItemMetadata *item;

    switch (*state) {
    case 0:
        data_03000E30.count = 0x40;
        g_state_03002810->field_674 = 0;
        g_state_03002810->modes[0] = 0;
        g_state_03002810->panel->state.bits.open = 0;
        g_state_03002810->modes[2] = 0;
        g_state_03002810->panel->state.bits.pressed = 0;
        g_state_03002810->entries[0].resource = 0;
        func_0804C834(data_03000E30.entries, 0x40);
        data_0201F463 = 0;
        func_080318E8();
        func_08035844(0);
        data_03002720.flags[1] = 4;
        g_state_03002810->panel->flags.bits.highlight = 0;
        g_state_03002810->panel->flags.bits.visible = 0;
        g_state_03002810->panel->field_19 = 0xF0;
        func_0804C4D4(data_03000E30.entries, 1, 0, 4, 24, 0, 0, data_0895030C, data_089511F8, 0x40);
        g_state_03002810->panel->field_18 = 0xF0;
        func_0804C4D4(data_03000E30.entries, 2, 0, 0xD4, 24, 0, 0, data_0895030C, data_089511F8, 0x46);
        func_08038324();
        g_state_03002810->entries[0].active = 1;
        g_state_03002810->entries[0].slot = g_state_02000000.selection - 1;
        func_08045390(0);
        for (i = 0; i < 5; i++) {
            u8 category;

            g_state_03002810->entries[i + 1].changed = 1;
            g_state_03002810->entries[i + 1].active = 0;
            category = g_state_02000000.records[i].category;
            if (category != 0 && g_state_02000000.records[i].selection != 0
                && !g_state_02000000.records[i].primary && !g_state_02000000.records[i].disabled) {
                g_state_03002810->entries[category].active = 1;
                g_state_03002810->entries[category].pending = 0;
                g_state_03002810->entries[category].frame = 0;
                g_state_03002810->entries[category].next = 1;
                g_state_03002810->entries[category].slot = g_state_02000000.records[i].selection - 1;
                g_state_03002810->entries[category].mode = g_state_02000000.records[i].mode + 1;
                g_state_03002810->entries[category].type = g_state_02000000.records[i].type;
                func_080376F4(category, 0);
            }
        }
        func_08035C48();
        func_08035D00(1);
        func_08035E04();
        func_08006ADC(&data_03002720, 2, (u32)func_08034E88);
        func_08006ADC(&data_03002720, 3, (u32)func_0804C044);
        *state = 1;
        break;
    case 1:
        result = 0;
        if (g_state_03002810->panel->field_a9 > 1)
            result = 1;
        if (g_state_03002810->panel->field_ac != 0) {
            g_state_03002810->panel->flags.bits.highlight = 0;
            g_state_03002810->panel->flags.bits.visible = 0;
            data_030009E0.second.mode = 6;
            data_030009E0.first.mode = 6;
            g_state_03002810->panel->field_a4 = 0;
            func_08044038();
            g_state_03002810->panel->flags.bits.locked = 1;
            g_state_03002810->panel->flags.bits.position = 0;
            func_08037428();
            func_08038B58();
            g_state_03002810->modes[1] = 30;
            g_state_03002810->timer = 8;
            data_0201F461 = 0x2F;
            data_0201F460 = 0x2F;
            *state = 0x2B;
        } else if (g_state_03002810->panel->field_a4 != 0 || g_state_03002810->panel->field_a9 == 2) {
            g_state_03002810->panel->flags.bits.highlight = 0;
            g_state_03002810->panel->flags.bits.visible = 0;
            data_030009E0.second.mode = 6;
            data_030009E0.first.mode = 6;
            g_state_03002810->panel->field_a4 = 0;
            func_08044038();
            g_state_03002810->panel->flags.bits.locked = 1;
            g_state_03002810->panel->flags.bits.position = 0;
            func_08037428();
            func_08038B58();
            g_state_03002810->modes[1] = 30;
            g_state_03002810->timer = 8;
            data_0201F461 = 0x2F;
            data_0201F460 = 0x2F;
            *state = 0x2B;
        } else if (g_state_03002810->field_84 != 0) {
            g_state_03002810->panel->flags.bits.highlight = 0;
            g_state_03002810->panel->flags.bits.visible = 0;
            data_030009E0.second.mode = 6;
            data_030009E0.first.mode = 6;
            g_state_03002810->panel->field_a4 = 0;
            func_08044038();
            g_state_03002810->panel->flags.bits.locked = 1;
            g_state_03002810->panel->flags.bits.position = 0;
            func_08037428();
            func_08038B58();
            g_state_03002810->modes[1] = 30;
            g_state_03002810->timer = 8;
            data_0201F461 = 0x2F;
            data_0201F460 = 0x2F;
            *state = 0x2B;
        } else {
            if (func_08044158(result) != 0) {
                g_state_03002810->panel->field_a4 = 0;
                func_08044038();
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                func_08037428();
                func_08038B58();
                g_state_03002810->modes[1] = 30;
                g_state_03002810->timer = 8;
                data_0201F461 = 0x2F;
                data_0201F460 = 0x2F;
                *state = 0x2B;
            } else {
                g_state_03002810->panel->field_20 = 0;
                func_08044038();
                g_state_03002810->timer = 8;
                data_0201F461 = 5;
                data_0201F460 = 0x41;
                *state = 0x2C;
                if (func_081417E8() != 12)
                    func_081416DC(12);
            }
        }
        break;
    case 2:
        *state = data_0201F460;
        break;
    case 3:
        *state = data_0201F460;
        break;
    case 5:
        if (g_state_03002810->field_80 != 0) {
            g_state_03002810->panel->flags.bits.enabled = 0;
            g_state_03002810->timer = 0;
            data_0201F461 = 0xFE;
            data_0201F462 = g_state_03002810->field_80;
            data_0201F460 = 0xFE;
            *state = 0x2D;
            break;
        }
        if (g_state_03002810->panel->state.bits.open) {
            data_03000000[0] = 0;
            data_03000000[1] = 0;
            func_08035844(0);
            g_state_03002810->modes[1] = 30;
            *state = 0x31;
            break;
        }
        if (g_state_03002810->panel->state.bits.pending) {
            data_03000000[0] = 0;
            data_03000000[1] = 0;
            func_08035844(0);
            g_state_03002810->modes[1] = 30;
            *state = 0x33;
            break;
        }
        /* Tested through the raw byte (movs #1; ands at 0x080323EA). */
        if (!(g_state_03002810->panel->flags.raw[0] & 1))
            break;
        if (g_state_03002810->panel->field_8c != 0) {
            g_state_03002810->panel->flags.bits.highlight = 0;
            g_state_03002810->panel->flags.bits.visible = 0;
            data_030009E0.second.mode = 6;
            data_030009E0.first.mode = 6;
            func_08035844(0);
            g_state_03002810->slots[1].result = 0;
            func_080359E4(1, 0x13);
            *state = 7;
            break;
        }
        if (g_state_03002810->panel->field_8b != 0) {
            g_state_03002810->panel->flags.bits.highlight = 0;
            g_state_03002810->panel->flags.bits.visible = 0;
            data_030009E0.second.mode = 6;
            data_030009E0.first.mode = 6;
            g_state_03002810->field_910 = 0;
            g_state_03002810->panel->flags.bits.locked = 0;
            func_0804413C();
            func_08035844(0);
            *state = 0x0D;
            break;
        }
        if (g_state_03002810->modes[0] != 0) {
            g_state_03002810->modes[0] = 0;
            func_08031658();
            if (g_state_03002810->panel->field_1a != 0
                && g_state_03002810->entries[0].slot == g_state_03002810->panel->field_1a - 1
                && g_state_03002810->panel->field_1b != 0) {
                g_state_03002810->panel->field_1c = g_state_03002810->panel->field_1a;
                g_state_03002810->panel->field_1d = g_state_03002810->panel->field_1b;
                g_state_03002810->panel->state.bits.marked = 1;
                func_080359E4(0, 3);
                break;
            }
        }
        if (g_state_03002810->modes[1] == 0) {
            if (data_03000000[0] & 2) {
                if (g_state_03002810->panel->field_1a != 0)
                    g_state_03002810->panel->flags.bits.highlight = 1;
                else
                    g_state_03002810->panel->flags.bits.highlight = 0;
                func_08037428();
                break;
            }
        } else {
            data_03000000[2] = 0;
            data_03000000[1] = 0;
            data_03000000[0] = 0;
        }
        if (data_03000000[1] == 1) {
            func_08031658();
            if (g_state_03002810->panel->field_1a != 0) {
                g_state_02000000.field_3c2b = 0;
                if (g_state_03002810->entries[0].slot == g_state_03002810->panel->field_1a - 1) {
                    if (g_state_03002810->panel->field_1b != 0) {
                        g_state_03002810->panel->field_1c = g_state_03002810->panel->field_1a;
                        g_state_03002810->panel->field_1d = g_state_03002810->panel->field_1b;
                        g_state_03002810->panel->state.bits.marked = 0;
                        func_080359E4(0, 3);
                    } else {
                        func_08141540(0x6A);
                    }
                } else {
                    found = func_080D1A18(&kind);
                    if (found != 0) {
                        func_08141540(0x64);
                        g_state_03002810->panel->field_aa = 0;
                        if (kind == 1) {
                            func_08035844(0);
                            g_state_03002810->panel->field_a9 = kind;
                            g_state_03002810->panel->field_20 = found;
                            g_state_03002810->panel->field_22 = 0xFFFF;
                            g_state_03002810->panel->field_a4 = 0xD3;
                            g_state_03002810->entries[0].frame = 0;
                            g_state_03002810->field_80 = 0x18;
                            g_state_03002810->panel->flags.bits.locked = 1;
                            g_state_03002810->panel->flags.bits.position = 0;
                            func_08037428();
                            func_08038B58();
                            data_0201F460 = 5;
                            *state = 0x35;
                        } else {
                            data_0201F464 = 0xB4;
                            func_08035844(0);
                            g_state_03002810->panel->field_a9 = kind;
                            g_state_03002810->panel->field_20 = found;
                            g_state_02000000.field_3c28 = found;
                            /* Index first, then the table base (0x080326A6-0x080326AE). */
                            item = &g_table_0855AE4C[g_state_03002810->panel->field_20];
                            g_state_03002810->panel->field_a4 = item->kind;
                            g_state_03002810->panel->field_22 = 0xFFFF;
                            g_state_03002810->panel->flags.bits.locked = 1;
                            g_state_03002810->panel->flags.bits.position = 0;
                            func_08037428();
                            func_08038B58();
                            g_state_03002810->panel->flags.bits.mode = 0;
                            data_0201F460 = 0x39;
                            *state = 0x37;
                        }
                    } else {
                        func_08141540(0x67);
                        g_state_03002810->panel->flags.bits.highlight = 0;
                        g_state_03002810->panel->flags.bits.visible = 0;
                        g_state_03002810->panel->flags.bits.locked = 1;
                        g_state_03002810->panel->flags.bits.position = 0;
                        g_state_03002810->field_9d = 0;
                        g_state_03002810->panel->state.bits.state = 2;
                        *state = 0x2E;
                    }
                    break;
                }
            } else {
                func_08141540(0x6D);
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = 0;
                func_08037428();
                func_08038B58();
                data_0201F460 = *state;
                *state = 0x36;
            }
        } else if (data_03000000[1] == 8) {
            func_08031658();
            func_08035844(0);
            func_080359E4(0, 1);
        } else if (data_03000000[1] == 0x100) {
            func_08031658();
            if ((g_state_03002810->panel->flags.raw[0] & 0x20) && g_state_03002810->panel->field_1a != 0) {
                g_state_03002810->panel->field_1c = g_state_03002810->panel->field_1a;
                g_state_03002810->panel->field_1d = g_state_03002810->panel->field_1b;
                func_08035844(0);
                func_080359E4(0, 4);
            }
        } else if (data_03000000[1] == 4) {
            if (g_state_03002810->panel->field_1b != 0) {
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                func_08035844(0);
                g_state_03002810->field_4b5 = data_030027A4;
                func_08031708(0x3F);
                func_08019A8C(data_02003CB0, data_0839191C[g_state_03002810->panel->field_1b],
                              data_03000990, data_030008B0);
                *state = 0x3E;
            }
        } else if (data_03000000[1] == 0x200) {
            func_08031674();
            func_08035844(0);
            func_080359E4(0, 5);
        }
        if (g_state_03002810->panel->field_1a != 0)
            g_state_03002810->panel->flags.bits.highlight = 1;
        else
            g_state_03002810->panel->flags.bits.highlight = 0;
        func_08037428();
        break;
    case 49:
        func_080359E4(0, 9);
        *state = 0x32;
        break;
    case 50:
        if (g_state_03002810->slots[0].state == 0xFF) {
            g_state_03002810->panel->state.bits.open = 0;
            g_state_03002810->panel->flags.bits.highlight = 1;
            g_state_03002810->panel->flags.bits.visible = 1;
            data_030009E0.second.mode = 5;
            data_030009E0.first.mode = 5;
            func_080358B0(1);
            g_state_03002810->modes[1] = 30;
            *state = 5;
        }
        func_08038B58();
        break;
    case 51:
        func_08035844(0);
        if (g_state_03002810->panel->flag_8f_0) {
            g_state_03002810->panel->flag_8f_0 = 0;
            g_state_03002810->panel->state.bits.pending = 0;
            func_08031708(0x80);
            func_0801174C(data_02003CB0, 1, 0x23, data_03000990, data_030008B0, 2, 6, 24, 4, 0x30D);
            func_08013428(-0x120);
            *state = 0x45;
        } else {
            func_08008818(g_state_03002810->field_c08, data_03000990, data_030008B0, 0xC1, -0x120);
            *state = 0x34;
        }
        break;
    case 52:
        if (func_08008880() != 0) {
            g_state_03002810->panel->state.bits.pending = 0;
            g_state_03002810->panel->flags.bits.highlight = 1;
            g_state_03002810->panel->flags.bits.visible = 1;
            data_030009E0.second.mode = 5;
            data_030009E0.first.mode = 5;
            func_080358B0(1);
            func_080314C8(1);
            func_08009920(g_state_02000000.speed);
            g_state_03002810->modes[1] = 30;
            *state = 5;
        }
        break;
    case 46:
        if (g_state_03002810->field_9d++ > 30) {
            g_state_03002810->panel->flags.bits.enabled = 0;
            g_state_03002810->field_674 = 0;
            g_state_03002810->modes[2] = 0;
            g_state_03002810->entries[0].resource = g_state_03002810->panel->field_1a - 1;
            func_08006ADC(&data_03002720, 1, (u32)func_080447B4);
            data_0201F460 = 5;
            *state = 0x2F;
        }
        break;
    case 7:
        if (g_state_03002810->slots[1].result == 3) {
            func_0803591C(1, CHOICE());
            *state = 8;
        }
        break;
    case 8:
        if (g_state_03002810->slots[1].result == 0xFF) {
            if (g_state_03002810->panel->field_1a != 0) {
                u8 count = g_state_03002810->panel->field_1b;

                if (count != 0) {
                    func_08141540(0x6A);
                    g_state_03002810->slots[1].result = 1;
                    func_080359E4(1, 0x13);
                    *state = 7;
                } else {
                    func_08141520(0xA6);
                    g_state_03002810->actions->map[CHOICE()].record = g_state_03002810->panel->field_1a;
                    g_state_03002810->actions->map[CHOICE()].flags = 1;
                    g_state_03002810->actions->map[CHOICE()].unknown_02 = 0;
                    g_state_03002810->panel->field_12 = 0;
                    func_0803A958(CHOICE(), 2);
                    g_state_03002810->panel->field_1b = CHOICE();
                    g_state_03002810->panel->field_8c = 0;
                    func_08035844(0);
                    g_state_03002810->field_684 = 0;
                    *state = 9;
                }
                break;
            }
        } else {
            if (g_state_03002810->panel->field_1a != 0)
                g_state_03002810->panel->field_12 = 2;
            else
                g_state_03002810->panel->field_12 = 1;
        }
        func_08037428();
        break;
    case 9: {
        /* The ROM loads &data_02003CB0 first, before the four stores (0x08032C46). */
        u8 *buffer = data_02003CB0;

        g_state_03002810->field_685 = 1;
        g_state_03002810->field_687 = 0x46;
        g_state_03002810->field_688 = 0;
        g_state_03002810->field_686 = g_state_03002810->panel->field_1b;
        func_0800543C(buffer, data_083AEC28);
        func_0814186C(buffer, data_060124C0, 0x4E0);
        func_08036CA8();
        *state = 10;
        break;
    }
    case 10:
        if (g_state_03002810->field_685 == 0) {
            func_0804C7A0(data_03000E30.entries, 3);
            g_state_03002810->field_684 = 0;
            *state = 0x12;
        }
        break;
    case 18:
        index = func_080376AC(g_state_03002810->field_684);
        if (index != 0) {
            func_08141520(0xA3);
            g_state_03002810->field_684 = index;
            g_state_03002810->field_686 = index - 1;
            g_state_03002810->field_685 = 2;
            g_state_03002810->field_687 = 30;
            *state = 0x13;
        } else {
            *state = 0x14;
        }
        break;
    case 19:
        if (g_state_03002810->field_685 == 0)
            *state = 0x12;
        break;
    case 20:
        g_state_03002810->field_674 = 0;
        g_state_03002810->panel->field_14 = 0;
        g_state_03002810->panel->field_16 = 0xF0;
        g_state_03002810->panel->flag_13_0 = 0;
        g_state_03002810->panel->flag_13_1 = 0;
        func_08035844(0);
        g_state_03002810->slots[0].state = 0x4E;
        if (g_state_03002810->panel->state.bits.ready) {
            g_state_03002810->panel->flags.bits.highlight = 1;
            g_state_03002810->panel->flags.bits.visible = 1;
            data_030009E0.second.mode = 5;
            data_030009E0.first.mode = 5;
            *state = 5;
            func_080358B0(1);
        } else {
            *state = data_0201F460;
        }
        break;
    case 24:
        if (g_state_03002810->counter++ > 60) {
            ActionEntry *entries = g_state_03002810->actions->entries;

            func_080D2E6C(&entries[g_state_03002810->panel->cursor - 1]);
            func_0804409C();
            g_state_03002810->entries[g_state_03002810->panel->cursor].frame = 0;
            g_state_03002810->entries[g_state_03002810->panel->cursor].available = 0;
            g_state_03002810->panel->reason = 0;
            g_state_03002810->panel->state.bits.state = 0;
            if (func_08044158(0) == 0) {
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = 0;
                func_08037428();
                func_08038B58();
                if (data_03002720.flags[1] == 4) {
                    data_030009E0.first.mode = 5;
                    data_030009E0.second.mode = 5;
                    if (entries[g_state_03002810->panel->cursor - 1].id == 0)
                        g_state_03002810->modes[0] = 1;
                    else
                        g_state_03002810->modes[0] = 0;
                    data_0201F461 = 5;
                    data_0201F460 = 0x30;
                    *state = 0x36;
                } else {
                    *state = 0x2F;
                }
            } else {
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                func_08037428();
                func_08038B58();
                data_0201F460 = 0x2F;
                *state = 0x35;
            }
            break;
        }
        /* The ROM loads the byte once, inserts the field twice (the increment, then
         * & 7) and stores it once, with the entry's address computed once
         * (0x08032FC0-0x08032FF2, and 0x08033252-0x08033284 in case 27).
         * `x = ++x & 7` modifies x twice without a sequence point, which standard C
         * leaves undefined; agbcc's result is (x + 1) & 7 on this 4-bit field.  No
         * well-defined form with one load, two inserts and one store was found. */
        if (g_state_03002810->counter & 1)
            g_state_03002810->entries[g_state_03002810->panel->cursor].frame
                = ++g_state_03002810->entries[g_state_03002810->panel->cursor].frame & 7;
        if (!(g_state_03002810->counter & 3))
            g_state_03002810->entries[g_state_03002810->panel->cursor].blink ^= 2;
        if ((data_03000000[1] & 2) && data_03002720.flags[1] != 4) {
            data_03002720.flags[1] = 4;
            g_state_03002810->panel->state.bits.pressed = 0;
            func_08141540(0x68);
        }
        break;
    case 27:
        if (g_state_03002810->counter++ > 50) {
            ActionEntry *entries = g_state_03002810->actions->entries;

            if (entries[g_state_03002810->panel->cursor - 1].id != 0) {
                s32 usable = 1;

                if (g_table_0855AE4C[entries[g_state_03002810->panel->cursor - 1].id].kind != 0) {
                    u8 type = g_table_0855AE4C[entries[g_state_03002810->panel->cursor - 1].id].kind;

                    if (g_table_08563A70[type].group != 0) {
                        u8 group_index = g_table_08563A70[type].group;

                        usable = g_table_08564670[group_index].type != 2;
                    }
                }
                if (usable)
                    func_080D1E70(func_080D2DE0(entries[g_state_03002810->panel->cursor - 1].id), 0);
                else
                    func_080D2EB4(&entries[g_state_03002810->panel->cursor - 1], 0);
            }
            func_080D0F74(&entries[g_state_03002810->panel->cursor - 1]);
            g_state_03002810->panel->reason = 0;
            g_state_03002810->panel->state.bits.state = 0;
            CpuFill16(0, &g_state_03002810->entries[g_state_03002810->panel->cursor],
                      sizeof(MenuEntry));
            func_0804409C();
            if (func_08044158(0) == 0) {
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = 0;
                func_08037428();
                func_08038B58();
                if (data_03002720.flags[1] == 4) {
                    data_0201F460 = 0x2F;
                    *state = 0x35;
                } else {
                    *state = 0x2F;
                }
            } else {
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                func_08037428();
                func_08038B58();
                data_0201F460 = 0x2F;
                *state = 0x35;
            }
            break;
        }
        /* The same step as in case 24 (0x08033252-0x08033284). */
        if (g_state_03002810->counter & 1)
            g_state_03002810->entries[g_state_03002810->panel->cursor].frame
                = ++g_state_03002810->entries[g_state_03002810->panel->cursor].frame & 7;
        if (g_state_03002810->counter > 30) {
            if (!(g_state_03002810->counter & 3))
                g_state_03002810->entries[g_state_03002810->panel->cursor].blink ^= 1;
        } else if (g_state_03002810->counter > 15) {
            g_state_03002810->entries[g_state_03002810->panel->cursor].blink ^= 1;
        } else {
            g_state_03002810->entries[g_state_03002810->panel->cursor].blink = 0;
        }
        if ((data_03000000[1] & 2) && data_03002720.flags[1] != 4) {
            data_03002720.flags[1] = 4;
            g_state_03002810->panel->state.bits.pressed = 0;
            func_08141540(0x68);
        }
        break;
    case 11:
        func_08141520(0xA6);
        g_state_02000000.flag_2E58_1 = 1;
        func_08038B2C();
        func_08030044(0, 0x1B, 1);
        g_state_03002810->panel->field_12 = 0;
        func_0803A958(CHOICE(), 2);
        g_state_03002810->panel->field_1b = CHOICE();
        g_state_03002810->panel->field_8c = 0;
        func_08035844(0);
        g_state_03002810->field_684 = 0;
        *state = 9;
        break;
    case 12:
        func_08141520(0xA6);
        g_state_02000000.flag_2E58_0 = 1;
        func_08038B00();
        func_08030044(0x1D, 8, 1);
        g_state_03002810->panel->field_12 = 0;
        func_0803A958(CHOICE(), 2);
        g_state_03002810->panel->field_1b = CHOICE();
        g_state_03002810->panel->field_8c = 0;
        func_08035844(0);
        g_state_03002810->field_684 = 0;
        *state = 9;
        break;
    case 41:
        if (g_state_03002810->slots[0].state == 0x50) {
            g_state_03002810->field_80 = 0x17;
            *state = 5;
        } else if (g_state_03002810->slots[0].state == 0x4D) {
            if (g_state_03002810->panel->field_8c != 0) {
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                data_030009E0.second.mode = 6;
                data_030009E0.first.mode = 6;
                g_state_03002810->panel->flags.bits.locked = 0;
                func_08035844(0);
                g_state_03002810->slots[1].result = 0;
                if (g_state_03002810->panel->field_8c == 1) {
                    g_state_03002810->panel->x = func_08035A20(0x1B) + 6;
                    g_state_03002810->panel->y = func_08035A44(0x1B) + 4;
                    data_0201F460 = 0x0B;
                    *state = 0x35;
                } else if (g_state_03002810->panel->field_8c == 0x1E) {
                    g_state_03002810->panel->x = func_08035A20(8) + 6;
                    g_state_03002810->panel->y = func_08035A44(8) + 4;
                    data_0201F460 = 0x0C;
                    *state = 0x35;
                } else {
                    func_080359E4(1, 0x13);
                    data_0201F460 = 0x29;
                    *state = 7;
                }
            }
        } else if (g_state_03002810->slots[0].state == 0xFF) {
            if (func_08044158(0) != 0) {
                *state = 0x2F;
            } else {
                g_state_03002810->panel->flags.bits.locked = 0;
                data_0201F460 = 5;
                *state = 0x30;
            }
        }
        break;
    case 40:
        if (g_state_03002810->slots[0].state == 0x50) {
            g_state_03002810->field_80 = 0x17;
            *state = 5;
        } else if (g_state_03002810->slots[0].state == 0x4D) {
            if (g_state_03002810->panel->field_8c != 0) {
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                data_030009E0.second.mode = 6;
                data_030009E0.first.mode = 6;
                g_state_03002810->panel->flags.bits.locked = 0;
                func_08035844(0);
                g_state_03002810->slots[1].result = 0;
                if (g_state_03002810->panel->field_8c == 1) {
                    g_state_03002810->panel->x = func_08035A20(0x1B) + 6;
                    g_state_03002810->panel->y = func_08035A44(0x1B) + 4;
                    data_0201F460 = 0x0B;
                    *state = 0x35;
                } else if (g_state_03002810->panel->field_8c == 0x1E) {
                    g_state_03002810->panel->x = func_08035A20(8) + 6;
                    g_state_03002810->panel->y = func_08035A44(8) + 4;
                    data_0201F460 = 0x0C;
                    *state = 0x35;
                } else {
                    func_080359E4(1, 0x13);
                    data_0201F460 = 0x28;
                    *state = 7;
                }
            }
        } else if (g_state_03002810->slots[0].state == 0xFF) {
            if (func_08044158(0) != 0) {
                *state = 0x2F;
            } else {
                g_state_03002810->panel->flags.bits.locked = 0;
                data_0201F460 = 5;
                *state = 0x30;
            }
        }
        break;
    case 21:
        func_080C9574(0x4B, 0);
        g_state_03002810->panel->flag_8f_0 = 0;
        g_state_03002810->panel->state.bits.pending = 0;
        func_08031708(0x80);
        func_0801174C(data_02003CB0, 1, 0x29, data_03000990, data_030008B0, 2, 6, 24, 4, 0x30D);
        func_08013428(-0x120);
        *state = 0x16;
        break;
    case 22:
        if (func_08011860() != 0) {
            func_08013364();
            if (func_08013380() == 0) {
                *state = 0x17;
            } else {
                func_08031714();
                g_state_03002810->panel->flags.bits.highlight = 1;
                g_state_03002810->panel->flags.bits.visible = 1;
                data_030009E0.second.mode = 5;
                data_030009E0.first.mode = 5;
                data_03000000[1] = 0;
                data_03000000[0] = 0;
                func_080358B0(1);
                g_state_03002810->modes[1] = 30;
                g_state_03002810->panel->flags.bits.closing = 0;
                *state = 0x2F;
            }
        }
        break;
    case 23:
        func_080358B0(1);
        g_state_03002810->panel->flags.bits.locked = 0;
        g_state_03002810->field_80 = 0x19;
        *state = 5;
        break;
    case 47:
        if (g_state_03002810->panel->flags.raw[1] & 2) {
            *state = 0x15;
            break;
        }
        if (data_03002720.flags[1] == 4) {
            if (g_state_03002810->panel->field_a4 != 0) {
                const ItemClass *item_class;
                const ItemGroup *group;

                func_0804413C();
                data_03002720.flags[1] = 4;
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = 0;
                func_08037428();
                func_08038B58();
                data_0201F464 = 0;
                /* Index first, then the table base (0x080338BA-0x080338C4, 0x08033D4E-0x08033D58). */
                item_class = &g_table_08563A70[g_state_03002810->panel->field_a4];
                g_state_03002810->panel->field_a8 = item_class->group;
                group = &g_table_08564670[g_state_03002810->panel->field_a8];
                if (group->consumable && g_state_03002810->panel->field_a6 == 0) {
                    g_state_03002810->panel->field_a6 = g_state_03002810->panel->field_a4;
                    g_state_03002810->panel->field_a4 = 0;
                    if (group->effect != 0) {
                        data_0201F460 = 0x24;
                        *state = 0x35;
                    } else {
                        data_0201F460 = 0x23;
                        *state = 0x35;
                    }
                } else if (g_state_03002810->panel->field_a9 == 1) {
                    data_0201F460 = 0x20;
                    *state = 0x35;
                } else if (g_state_03002810->panel->field_a9 == 2) {
                    data_0201F464 = 0xB4;
                    func_08035844(0);
                    g_state_03002810->panel->flags.bits.mode = 2;
                    func_081416DC(10);
                    data_0201F461 = 0x22;
                    data_0201F460 = 0x1E;
                    *state = 0x35;
                } else {
                    g_state_03002810->panel->field_a6 = 0;
                    g_state_03002810->panel->flags.bits.mode = 1;
                    func_081416DC(10);
                    data_0201F461 = 0x20;
                    data_0201F460 = 0x1E;
                    *state = 0x35;
                }
            } else if (g_state_03002810->panel->field_ae != 0) {
                func_0804413C();
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                func_08035844(0);
                func_080359E4(0, 8);
                *state = 0x28;
            } else if (g_state_03002810->panel->field_ad != 0) {
                func_0804413C();
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                func_08035844(0);
                func_080359E4(0, 8);
                *state = 0x28;
            } else if (g_state_03002810->panel->field_ac != 0) {
                func_0804413C();
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                func_08035844(0);
                func_080359E4(0, 8);
                *state = 0x29;
            } else if (g_state_03002810->panel->reason == 1) {
                for (j = 0; j < 5; j++) {
                    if (g_state_03002810->entries[j + 1].active)
                        g_state_03002810->entries[j + 1].hidden = 0;
                }
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                g_state_03002810->entries[g_state_03002810->panel->cursor].available = 1;
                g_state_03002810->entries[g_state_03002810->panel->cursor].blink = 0;
                func_08037428();
                func_08038B58();
                func_08141520(0x9D);
                data_0201F460 = 0x18;
                *state = 0x35;
            } else if (g_state_03002810->panel->reason == 2) {
                if (g_state_03002810->entries[g_state_03002810->panel->cursor].active) {
                    g_state_03002810->panel->flags.bits.locked = 1;
                    g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                    g_state_03002810->entries[g_state_03002810->panel->cursor].available = 1;
                    g_state_03002810->entries[g_state_03002810->panel->cursor].blink = 0;
                    func_08037428();
                    func_08038B58();
                    func_08141520(0x9E);
                    data_0201F460 = 0x1B;
                    *state = 0x35;
                } else {
                    g_state_03002810->counter = 100;
                    *state = 0x1B;
                }
            } else {
                /* BUG: unlike the same block in state 5 and in the other half of
                 * this case, this one has no break or else, so the state 0x0D it
                 * sets (0x08033C90) is overwritten with 0x30 below (0x08033CC2).
                 * field_8b is the count func_080447B4 stores from func_080CFAD4
                 * (0x08044B44-0x08044B4E).  The trigger: task 1 (func_080447B4,
                 * whose phase byte is data_03002720.flags[1]) has reached its
                 * final phase 4 with nothing selected and entries pending.  This
                 * block runs, then the plain return; state 0x30's
                 * func_080358B0(1) re-enables the panel, so state 5's own copy of
                 * the block starts state 0x0D two passes late, with field_8b
                 * intact, after the panel has hidden, shown and hidden again
                 * (docs/bugs/0803197C).  BUGFIX leaves as state 5 does. */
                if (g_state_03002810->panel->field_8b != 0) {
                    g_state_03002810->panel->flags.bits.highlight = 0;
                    g_state_03002810->panel->flags.bits.visible = 0;
                    data_030009E0.second.mode = 6;
                    data_030009E0.first.mode = 6;
                    g_state_03002810->field_910 = 0;
                    g_state_03002810->panel->flags.bits.locked = 0;
                    func_0804413C();
                    func_08035844(0);
                    *state = 0x0D;
#ifdef BUGFIX
                    break;
#endif
                }
                if (g_state_03002810->panel->field_aa == 0)
                    g_state_03002810->modes[0] = 1;
                g_state_03002810->panel->flags.bits.locked = 0;
                data_0201F460 = 5;
                *state = 0x30;
            }
        } else {
            if ((data_03000000[0] & 2) && !g_state_03002810->panel->state.bits.pressed) {
                g_state_03002810->panel->state.bits.pressed = 1;
                func_08141540(0x68);
            }
            if (g_state_03002810->panel->field_a4 != 0) {
                const ItemClass *item_class;
                const ItemGroup *group;

                func_0804413C();
                data_03002720.flags[1] = 4;
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = 0;
                func_08037428();
                func_08038B58();
                data_0201F464 = 0;
                /* Index first, then the table base (0x080338BA-0x080338C4, 0x08033D4E-0x08033D58). */
                item_class = &g_table_08563A70[g_state_03002810->panel->field_a4];
                g_state_03002810->panel->field_a8 = item_class->group;
                group = &g_table_08564670[g_state_03002810->panel->field_a8];
                if (group->consumable && g_state_03002810->panel->field_a6 == 0) {
                    g_state_03002810->panel->field_a6 = g_state_03002810->panel->field_a4;
                    g_state_03002810->panel->field_a4 = 0;
                    if (group->effect != 0) {
                        data_0201F460 = 0x24;
                        *state = 0x35;
                    } else {
                        data_0201F460 = 0x23;
                        *state = 0x35;
                    }
                } else if (g_state_03002810->panel->field_a9 == 1) {
                    data_0201F460 = 0x20;
                    *state = 0x35;
                } else if (g_state_03002810->panel->field_a9 == 2) {
                    data_0201F464 = 0xB4;
                    func_08035844(0);
                    g_state_03002810->panel->flags.bits.mode = 2;
                    func_081416DC(10);
                    data_0201F461 = 0x22;
                    data_0201F460 = 0x1E;
                    *state = 0x35;
                } else {
                    g_state_03002810->panel->field_a6 = 0;
                    g_state_03002810->panel->flags.bits.mode = 1;
                    func_081416DC(10);
                    data_0201F461 = 0x20;
                    data_0201F460 = 0x1E;
                    *state = 0x35;
                }
            } else if (g_state_03002810->panel->field_ae != 0) {
                func_0804413C();
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                func_08035844(0);
                func_080359E4(0, 8);
                *state = 0x28;
            } else if (g_state_03002810->panel->field_ac != 0) {
                func_0804413C();
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                func_08035844(0);
                func_080359E4(0, 8);
                *state = 0x29;
            } else if (g_state_03002810->panel->reason == 1) {
                for (j = 0; j < 5; j++) {
                    if (g_state_03002810->entries[j + 1].active)
                        g_state_03002810->entries[j + 1].hidden = 0;
                }
                g_state_03002810->panel->flags.bits.locked = 1;
                g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                g_state_03002810->entries[g_state_03002810->panel->cursor].available = 1;
                g_state_03002810->entries[g_state_03002810->panel->cursor].blink = 0;
                func_08037428();
                func_08038B58();
                func_08141520(0x9D);
                data_0201F460 = 0x18;
                *state = 0x35;
            } else if (g_state_03002810->panel->reason == 2) {
                if (g_state_03002810->entries[g_state_03002810->panel->cursor].active) {
                    g_state_03002810->panel->flags.bits.locked = 1;
                    g_state_03002810->panel->flags.bits.position = g_state_03002810->panel->cursor;
                    g_state_03002810->entries[g_state_03002810->panel->cursor].available = 1;
                    g_state_03002810->entries[g_state_03002810->panel->cursor].blink = 0;
                    func_08037428();
                    func_08038B58();
                    func_08141520(0x9E);
                    data_0201F460 = 0x1B;
                    *state = 0x35;
                } else {
                    g_state_03002810->counter = 100;
                    *state = 0x1B;
                }
            } else if (g_state_03002810->panel->field_8b != 0) {
                g_state_03002810->panel->flags.bits.highlight = 0;
                g_state_03002810->panel->flags.bits.visible = 0;
                data_030009E0.second.mode = 6;
                data_030009E0.first.mode = 6;
                g_state_03002810->field_910 = 0;
                g_state_03002810->panel->flags.bits.locked = 0;
                func_0804413C();
                func_08035844(0);
                *state = 0x0D;
            } else {
                func_08037428();
            }
        }
        break;
    case 13: {
        u8 entry = g_state_03002810->panel->choices[g_state_03002810->field_910];

        if (g_state_03002810->field_910 <= 30 && entry != 0) {
            u8 choice;
            u8 slot;

            func_08141570(1, 0xA3);
            choice = entry & 0x7F;
            slot = func_08036330(choice);
            slot--;
            g_state_03002810->panel->x = func_08035A20(slot) + 6;
            g_state_03002810->panel->y = func_08035A44(slot) + 4;
            g_state_03002810->field_686 = choice - 1;
            g_state_03002810->field_687 = 0x78;
            g_state_03002810->field_688 = 0;
            g_state_03002810->field_685 = 2;
            if (entry < 0x80)
                data_0201F460 = 0x0E;
            else
                data_0201F460 = 0x10;
            *state = 0x35;
        } else {
            g_state_03002810->panel->field_8b = 0;
            g_state_03002810->panel->flags.bits.locked = 1;
            g_state_03002810->panel->flags.bits.position = 0;
            g_state_03002810->panel->flags.bits.highlight = 1;
            g_state_03002810->panel->flags.bits.visible = 1;
            data_030009E0.second.mode = 5;
            data_030009E0.first.mode = 5;
            data_0201F460 = 0x2F;
            *state = 0x35;
        }
        func_08037428();
        break;
    }
    case 14:
        g_state_03002810->slots[0].result = 0;
        func_080359E4(0, 10);
        data_0201F460 = 0x0D;
        *state = 0x0F;
        break;
    case 15:
        if (g_state_03002810->slots[0].state == 0xFF) {
            g_state_03002810->field_910++;
            *state = data_0201F460;
        }
        break;
    case 16:
        g_state_03002810->slots[0].result = 0;
        func_080359E4(0, 11);
        data_0201F460 = 0x0D;
        *state = 0x0F;
        break;
    case 48:
        if (g_state_03002810->slots[0].state != 0x4D && func_081417E8() != 12)
            func_081416DC(12);
        g_state_03002810->panel->flags.bits.highlight = 1;
        g_state_03002810->panel->flags.bits.visible = 1;
        func_080358B0(1);
        *state = data_0201F460;
        break;
    case 30:
        data_0201F464 = 0;
        if (g_state_03002810->panel->field_aa != 0) {
            g_state_03002810->entries[0].x += 8;
            g_state_03002810->entries[g_state_03002810->panel->field_aa].x -= 8;
            g_state_03002810->entries[g_state_03002810->panel->field_aa].frame = 7;
            g_state_03002810->entries[0].frame = 1;
        } else {
            g_state_03002810->entries[0].frame = 0;
        }
        *state = 0x1F;
        break;
    case 31: {
        s8 offsets[10] = {0, 1, 0, -1, 0, 1, 0, -1, 0, 0};

        if (data_0201F464++ > 120) {
            data_0201F464 = 0;
            *state = data_0201F461;
        } else {
            g_state_03002810->entries[0].x += offsets[data_0201F464 % 10];
            g_state_03002810->entries[g_state_03002810->panel->field_aa].x -= offsets[data_0201F464 % 10];
        }
        break;
    }
    case 32:
        if ((data_03000000[1] & 1) || data_0201F464++ > 60) {
            g_state_02000000.field_3c28 = 0;
            g_state_02000000.field_3c2a = g_state_03002810->panel->field_a4;
            func_0800A040(&g_table_08563A70[g_state_03002810->panel->field_a4]);
            g_state_03002810->field_80 = 0x18;
            *state = 5;
        }
        break;
    case 33:
        if (g_state_03002810->panel->field_aa != 0)
            g_state_02000000.field_3c28 = g_state_02000000.records[g_state_03002810->panel->field_aa - 1].id;
        else
            g_state_02000000.field_3c28 = 0;
        g_state_02000000.field_3c2a = g_state_03002810->panel->field_a4;
        func_0800A040(&g_table_08563A70[g_state_03002810->panel->field_a4]);
        g_state_03002810->field_80 = 0x18;
        *state = 5;
        break;
    case 34:
        g_state_03002810->panel->cursor = 0;
        if (g_state_03002810->panel->field_aa != 0)
            g_state_02000000.field_3c28 = g_state_02000000.records[g_state_03002810->panel->field_aa - 1].id;
        g_state_02000000.field_3c2a = g_state_03002810->panel->field_a4;
        g_state_03002810->panel->field_20 = g_state_03002810->panel->field_a4;
        g_state_03002810->panel->field_22 = 0xFFFF;
        func_0800A040(&g_table_08563A70[g_state_03002810->panel->field_a4]);
        g_state_03002810->field_80 = 0x18;
        *state = 5;
        break;
    case 36: {
        s8 offsets[10] = {0, 1, 1, 0, 1, 0, -1, 0, -1, -1};

        if (++data_0201F464 == 1) {
            g_state_03002810->entries[0].x += 8;
            g_state_03002810->entries[0].frame = 1;
            g_state_03002810->entries[g_state_03002810->panel->field_aa].x -= 8;
            g_state_03002810->entries[g_state_03002810->panel->field_aa].frame = 7;
        } else if (data_0201F464++ > 60) {
            data_0201F464 = 0;
            *state = 0x25;
        } else {
            g_state_03002810->entries[0].x += offsets[data_0201F464 % 10];
            g_state_03002810->entries[g_state_03002810->panel->field_aa].x -= offsets[data_0201F464 % 10];
        }
        break;
    }
    case 37:
        g_state_03002810->panel->flags.bits.highlight = 0;
        g_state_03002810->panel->flags.bits.visible = 0;
        data_030009E0.second.mode = 6;
        func_08035844(0);
        func_080359E4(0, 7);
        *state = 0x26;
        break;
    case 38:
        if (g_state_03002810->slots[0].state == 0xFF) {
            u8 ok = 0;

            if (g_state_03002810->panel->field_a9 == 6) {
                g_state_03002810->panel->field_ae = 6;
            } else if (g_state_03002810->panel->field_a9 == 7) {
                g_state_03002810->panel->field_ae = 7;
            } else if (g_state_03002810->panel->field_a9 == 4) {
                ok = 1;
                g_state_03002810->panel->field_ae = 0;
            } else if (g_state_03002810->panel->field_a9 == 5) {
                ok = 1;
                g_state_03002810->panel->field_ae = 0;
            }
            if (ok) {
                g_state_03002810->panel->flags.bits.mode = 1;
                func_081416DC(10);
                data_0201F464 = 0;
                g_state_03002810->entries[0].frame = 1;
                g_state_03002810->entries[g_state_03002810->panel->field_aa].frame = 7;
                g_state_03002810->panel->field_a4 = g_state_03002810->panel->field_a6;
                g_state_03002810->panel->field_a6 = 0;
                data_0201F461 = 0x21;
                *state = 0x1F;
            } else {
                *state = 0x2F;
            }
        }
        break;
    case 35:
        g_state_03002810->panel->field_a9 = 4;
        data_0201F464 = 0;
        g_state_03002810->panel->field_ae = 0;
        g_state_03002810->panel->flags.bits.mode = 1;
        func_081416DC(10);
        g_state_03002810->panel->field_a4 = g_state_03002810->panel->field_a6;
        g_state_03002810->panel->field_a6 = 0;
        data_0201F461 = 0x21;
        *state = 0x1E;
        break;
    case 62:
        g_state_03002810->panel->flags.bits.highlight = 0;
        g_state_03002810->panel->flags.bits.visible = 0;
        func_08035844(0);
        *state = 0x3F;
        break;
    case 63:
        if (func_08011860() != 0) {
            g_state_03002810->panel->flags.bits.highlight = 1;
            g_state_03002810->panel->flags.bits.visible = 1;
            func_080358B0(1);
            func_08031708(g_state_03002810->field_4b5);
            g_state_03002810->modes[1] = 30;
            *state = 5;
        }
        break;
    case 65:
        index = func_080C9540(0x33);
        if (index == 0) {
            func_08035844(0);
            g_state_03002810->panel->flags.bits.highlight = 0;
            func_0801174C(data_03002740[12], 2, 3, data_03000990, data_030008B0, 2, 2, 24, 0, 0x130);
            func_0801339C(2);
            func_08013428(-0x120);
            func_08013404(func_080318D0, func_080318DC);
            *state = 0x42;
        } else {
            g_state_03002810->panel->flags.bits.visible = 1;
            *state = data_0201F461;
        }
        break;
    case 66:
        if (func_08011860() != 0)
            *state = 0x43;
        if (data_03000000[1] & 3)
            func_08038B58();
        func_08036D44();
        func_0803701C(0);
        break;
    case 67:
        func_08141540(0x69);
        g_state_03002810->panel->flags.bits.visible = 1;
        g_state_03002810->panel->flags.bits.highlight = 1;
        func_080358B0(1);
        func_080C9574(0x33, 1);
        *state = data_0201F461;
        break;
    case 43:
        if (--g_state_03002810->timer == 0) {
            func_0814186C(g_state_03002810->palette, data_03003860, 0x100);
            *state = data_0201F460;
            data_0201F460 = data_0201F461;
        } else {
            func_0804BDDC(8, g_state_03002810->timer);
        }
        break;
    case 44:
        if (--g_state_03002810->timer == 0) {
            func_080358B0(1);
            g_state_03002810->modes[1] = 30;
            func_0814186C(g_state_03002810->palette, data_03003860, 0x100);
            *state = data_0201F460;
            data_0201F460 = data_0201F461;
        } else {
            func_0804BDDC(8, g_state_03002810->timer);
        }
        break;
    case 45:
        if (++g_state_03002810->timer > 7) {
            CpuFill16(0, data_03003860, 0x400);
            *state = data_0201F460;
            data_0201F460 = data_0201F461;
        } else {
            func_0804BDDC(8, g_state_03002810->timer);
        }
        break;
    case 56:
        if (data_0201F464 == 0)
            *state = 0x22;
        else
            data_0201F464--;
        break;
    case 57:
        if (data_0201F464 == 0)
            *state = 0x22;
        else
            data_0201F464--;
        break;
    case 53:
        if (g_state_03002810->panel->busy == 0) {
            *state = data_0201F460;
            data_0201F460 = data_0201F461;
        }
        break;
    case 54:
        if (g_state_03002810->panel->busy == 0) {
            g_state_03002810->panel->flags.bits.locked = 0;
            *state = data_0201F460;
            data_0201F460 = data_0201F461;
        }
        break;
    case 55:
        if (g_state_03002810->panel->busy == 0) {
            g_state_03002810->panel->flags.bits.mode = 2;
            func_081416DC(10);
            *state = data_0201F460;
            data_0201F460 = data_0201F461;
        }
        break;
    case 252:
        if (data_03002720.flags[2] == 0xFF)
            *state = data_0201F460;
        break;
    case 69:
        if (func_08011860() != 0) {
            func_08013364();
            if (func_08013380() == 0) {
                *state = 0x46;
            } else {
                func_08031714();
                g_state_03002810->panel->flags.bits.highlight = 1;
                g_state_03002810->panel->flags.bits.visible = 1;
                data_030009E0.second.mode = 5;
                data_030009E0.first.mode = 5;
                data_03000000[1] = 0;
                data_03000000[0] = 0;
                func_080358B0(1);
                g_state_03002810->modes[1] = 30;
                *state = 5;
            }
        }
        break;
    case 70:
        func_08141748(2);
        g_state_03002810->panel->flags.bits.enabled = 0;
        g_state_03002810->timer = 0;
        data_0201F461 = 0x44;
        data_0201F462 = 0x44;
        data_0201F460 = 0x44;
        *state = 0x2D;
        break;
    case 68:
        func_08031714();
        data_03000ED0[0] = 0xA3;
        data_03000ED0[1] = 0x5D;
        for (;;)
            func_08003398();
    case 254:
        func_08031978();
        g_state_03002810->result = data_0201F462;
        break;
    case 255:
        func_08031978();
        g_state_03002810->result = 0xFD;
        break;
    }
    func_08038B58();
    g_state_03002810->panel->flags.bits.frame++;
    func_080365B8();
    func_08036D44();
    func_0803701C(0);
}
