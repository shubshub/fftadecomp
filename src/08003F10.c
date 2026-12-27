#include "ffta.h"

/* Complete target [0x08003F10, 0x08004AC0): 2992 bytes, 1211 instructions,
 * with two jump tables (0x08004058: commands 3-22, 0x080044C8: phases 1-24).
 *
 * The per-frame step of the multi-player link: it exchanges one packet through
 * func_08004E10, reads the partner's packet (data_03002780[peer]), acts on its
 * command, then builds the next packet for the current phase.  The transfer
 * fields at 0x12C-0x150 are the ones func_08003D20 and func_08003D9C set up.
 */

/* SIOCNT (0x04000128) in multi-player mode, as src/08004E10.c declares it. */
typedef struct {
    u16 baud_rate : 2;
    u16 si_terminal : 1;
    u16 sd_terminal : 1;
    u16 id : 2;
    u16 error : 1;
    u16 start : 1;
    u16 unknown_08 : 4;
    u16 mode : 2;
    u16 irq_enable : 1;
    u16 unknown_0F : 1;
} SioControl08003F10;

typedef struct {
    u8 flags; /* bit 3: this unit is the parent */
    u8 unknown_001[8];
    u8 active;
    u8 unknown_00A[0x116];
    u16 errors;
    u16 timer;
    u8 phase;
    u8 remote_phase;
    u8 unknown_126[2];
    u16 repeat;
    u8 unknown_12A[2];
    u16 send_counter;
    u16 receive_counter;
    u16 send_chunks;
    u16 receive_chunks;
    u16 send_position;
    u16 receive_position;
    u16 send_count;
    u16 receive_count;
    u16 send_checksum;
    u16 receive_checksum;
    u8 id;
    u8 remote_id;
    u8 unknown_142[2];
    u16 *source;        /* data this unit sends */
    u16 *destination;   /* where the one-way transfer lands */
    u16 *remote_source; /* the partner's source, sent in the 0x0C header */
    u16 *receive;       /* where the two-way transfer lands */
} LinkState08003F10;

/* One multi-player transfer: the header halfword carries the command in bits
 * 0-4, the sender's id in bits 5-7 and a checksum in the high byte. */
typedef struct {
    u16 header;
    u16 arg;
    u16 data[6];
} LinkPacket08003F10;

/* A short message: the argument and payload words of one packet. */
typedef struct {
    u16 arg;
    u16 data[6];
} LinkMessage08003F10;

extern LinkState08003F10 data_030028A0;
extern u32 data_030009D0;
extern u32 data_03000E58;
extern LinkPacket08003F10 data_03000870;
extern u16 data_03002780[4][8];
extern LinkMessage08003F10 data_03002890;
extern u16 data_03002B40;
extern LinkMessage08003F10 data_03002B50;
extern u16 data_03002B64;
extern u32 func_08004E10(const void *send, void *receive);
extern void func_08004C40(void);
extern u16 func_080027B8(const u8 *data, u16 count);
extern void func_0814186C(const void *source, void *destination, u32 control);

u32 func_08003F10(void)
{
    s32 peer;
    u8 cmd;
    u8 check;
    u16 seq;
    u16 fill;
    u16 n;
    u8 sum;
    s32 i;

    if (!data_030028A0.active)
        return 1;
    data_030009D0 = data_03000E58;
    data_03000E58 = func_08004E10(&data_03000870, data_03002780);
    if (!(data_030028A0.flags & 8) && ((SioControl08003F10 *)0x04000128)->id != 1) {
        if (data_030028A0.timer > 70) {
            func_08004C40();
            data_030028A0.errors++;
            data_030028A0.timer = 0;
        } else
            data_030028A0.timer++;
        return 1;
    }
    if (data_03000E58 != 3) {
        if (data_030028A0.timer > 70) {
            data_030028A0.errors++;
            data_030028A0.timer = 0;
        } else
            data_030028A0.timer++;
        return 1;
    }

    peer = (data_030028A0.flags >> 3) & 1;
    data_030028A0.timer = 0;
    cmd = data_03002780[peer][0] & 0x1F;
    data_030028A0.remote_id = (u8)data_03002780[peer][0] >> 5;
    check = data_03002780[peer][0] >> 8;
    seq = data_03002780[peer][1];
    data_030028A0.remote_phase = cmd;
    fill = 0;
    func_0814186C(&fill, &data_03000870, 0x01000008);

    switch (cmd) {
    case 5:
        data_030028A0.phase = 8;
        data_030028A0.receive_counter = 0;
        data_030028A0.receive_position = 0;
        data_030028A0.receive_count = data_03002780[peer][1];
        data_030028A0.receive_chunks = (data_030028A0.receive_count + 5) / 6;
        data_030028A0.destination =
            (u16 *)(data_03002780[peer][2] | (data_03002780[peer][3] << 16));
        break;
    case 9:
        data_030028A0.send_counter = data_03002780[peer][1];
        data_030028A0.send_position = data_030028A0.send_counter * 6;
        data_030028A0.phase = 5;
        break;
    case 15:
        data_030028A0.send_position = 0;
        data_030028A0.send_counter = 0;
        data_030028A0.phase = 15;
        break;
    case 3:
    case 4:
    case 10:
    case 22:
        data_03002890.arg = data_03002780[peer][1];
        for (i = 0; i < 6; i++)
            data_03002890.data[i] = data_03002780[peer][2 + i];
        break;
    case 6:
        if (data_030028A0.phase != 8) {
            if (data_030028A0.phase == 18 || data_030028A0.phase == 1) {
                data_030028A0.receive_counter = 0;
                data_030028A0.receive_position = 0;
                data_03000870.header = 9;
                data_03000870.arg = data_030028A0.receive_counter;
            } else {
                func_08004C40();
                data_030028A0.errors = 10;
            }
            break;
        }
        if (seq == data_030028A0.receive_counter) {
            data_030028A0.receive_counter++;
            if (data_030028A0.receive_count - data_030028A0.receive_position > 6)
                n = 6;
            else {
                n = data_030028A0.receive_count - data_030028A0.receive_position;
                data_030028A0.repeat = 4;
                data_030028A0.phase = 18;
            }
            for (i = 0; i < n; i++)
                data_030028A0.destination[data_030028A0.receive_position++] =
                    data_03002780[peer][2 + i];
        } else if (seq > data_030028A0.receive_counter) {
            data_03000870.header = 9;
            data_03000870.arg = data_030028A0.receive_counter;
        }
        break;
    case 18:
        data_030028A0.repeat = 3;
        break;
    case 17:
        if (data_030028A0.phase == 8) {
            data_03000870.header = ((data_030028A0.id & 7) << 5) | 9;
            data_03000870.arg = data_030028A0.receive_counter;
            return 1;
        }
        break;
    case 12:
        data_030028A0.phase = 14;
        data_030028A0.receive_counter = 0;
        data_030028A0.send_counter = 0;
        data_030028A0.receive_position = 0;
        data_030028A0.send_position = 0;
        data_030028A0.receive_count = data_03002780[peer][1];
        data_030028A0.send_count = data_03002780[peer][2];
        data_030028A0.send_chunks = (data_030028A0.send_count + 5) / 6;
        data_030028A0.receive_chunks = (data_030028A0.receive_count + 5) / 6;
        data_030028A0.receive =
            (u16 *)(data_03002780[peer][3] | (data_03002780[peer][4] << 16));
        data_030028A0.source =
            (u16 *)(data_03002780[peer][5] | (data_03002780[peer][6] << 16));
        data_03002B40 = 0;
        data_030028A0.send_checksum =
            ~func_080027B8((u8 *)data_030028A0.source, data_030028A0.send_count);
        break;
    case 14:
        if (data_030028A0.phase != 14 && data_030028A0.phase != 12
            && data_030028A0.phase != 20)
            return 1;
        if (seq == data_030028A0.receive_counter) {
            sum = 0;
            for (i = 0; i < 6; i++) {
                sum += data_03002780[peer][2 + i];
                sum += data_03002780[peer][2 + i] >> 8;
            }
            if (sum != check)
                break;
            if (data_030028A0.receive_count - data_030028A0.receive_position > 6)
                n = 6;
            else {
                n = data_030028A0.receive_count - data_030028A0.receive_position;
                if (data_030028A0.phase == 20)
                    data_030028A0.phase = 19;
                else
                    data_030028A0.phase = 16;
            }
            for (i = 0; i < n; i++)
                data_030028A0.receive[data_030028A0.receive_position++] =
                    data_03002780[peer][2 + i];
            data_030028A0.receive_counter++;
        } else if (seq > data_030028A0.receive_counter) {
            data_030028A0.receive_position = 0;
            data_030028A0.receive_counter = 0;
            data_03000870.header = ((data_030028A0.id & 7) << 5) | 15;
            return 1;
        }
        break;
    }

    switch (data_030028A0.phase) {
    case 23:
        data_03000870.header = 2;
        data_030028A0.phase = 1;
        break;
    case 1:
        data_03000870.header = 1;
        break;
    case 24:
        if (data_030028A0.repeat != 0) {
            data_03000870.header = 2;
            data_030028A0.repeat--;
        } else
            data_030028A0.phase = 1;
        break;
    case 2:
        data_03000870.header = 2;
        break;
    case 18:
        if (data_030028A0.repeat != 0) {
            data_03000870.header = 18;
            data_030028A0.repeat--;
        } else
            data_030028A0.phase = 1;
        break;
    case 17:
        if (cmd == 18 || cmd == 1) {
            data_030028A0.repeat = 3;
            data_030028A0.phase = 21;
        } else if (cmd == 9) {
            data_030028A0.send_counter = data_03002780[peer][1];
            data_030028A0.send_position = data_030028A0.send_counter * 6;
            data_030028A0.phase = 5;
        } else
            data_03000870.header = 17;
        break;
    case 21:
        if (data_030028A0.repeat == 0 || cmd == 1)
            data_030028A0.phase = 1;
        else {
            data_03000870.header = 17;
            data_030028A0.repeat--;
        }
        break;
    case 19:
        if (cmd == 1)
            data_030028A0.phase = 1;
        else if (cmd == 20) {
            data_03000870.header = 20;
            data_030028A0.phase = 23;
        } else
            data_03000870.header = 20;
        break;
    case 20:
        data_03000870.header = 20;
        if (data_030028A0.receive_count == data_030028A0.receive_position) {
            if (cmd == 20 || cmd == 1)
                data_030028A0.phase = 23;
        } else if (data_030028A0.repeat == 0) {
            data_030028A0.receive_counter = 0;
            data_030028A0.receive_position = 0;
            data_030028A0.repeat = data_030028A0.receive_chunks * 2;
            data_03000870.header = ((data_030028A0.id & 7) << 5) | 15;
            return 1;
        } else
            data_030028A0.repeat--;
        break;
    case 22:
        data_03000870.header = 22;
        data_03000870.arg = 0;
        for (i = 0; i < 6; i++)
            data_03000870.data[i] = data_03002B50.data[i];
        data_030028A0.phase = 1;
        break;
    case 3:
        data_03000870.header = 3;
        data_03000870.arg = data_03002B50.arg;
        for (i = 0; i < 6; i++)
            data_03000870.data[i] = data_03002B50.data[i];
        data_030028A0.phase = 1;
        break;
    case 4:
        data_03000870.header = 4;
        data_03000870.arg = 0;
        data_03000870.data[0] = data_03002B50.data[0];
        data_030028A0.phase = 1;
        break;
    case 10:
        data_03000870.header = 10;
        data_03000870.arg = data_03002B50.arg;
        for (i = 0; i < 6; i++)
            data_03000870.data[i] = data_03002B50.data[i];
        data_030028A0.phase = 1;
        break;
    case 5:
        if (cmd == 7) {
            data_03000870.header = 6;
            data_03000870.arg = data_030028A0.send_counter++;
            if (data_030028A0.send_count - data_030028A0.send_position > 6)
                n = 6;
            else {
                n = data_030028A0.send_count - data_030028A0.send_position;
                data_030028A0.phase = 17;
            }
            for (i = 0; i < n; i++)
                data_03000870.data[i] = data_030028A0.source[data_030028A0.send_position++];
        } else if (data_030028A0.send_counter == 0) {
            data_03000870.data[1] = (u32)data_030028A0.destination >> 16;
            data_03000870.data[0] = (u32)data_030028A0.destination;
            data_03000870.arg = data_030028A0.send_count;
            data_03000870.header = 5;
        }
        break;
    case 8:
        data_03000870.arg = data_030028A0.receive_counter;
        data_03000870.header = 7;
        break;
    case 12:
        data_03002B40 = 0;
        if (cmd != 13 && cmd != 14) {
            if (data_030028A0.send_counter == 0) {
                data_03000870.header = 12;
                data_03000870.arg = data_030028A0.send_count;
                data_03000870.data[0] = data_030028A0.receive_count;
                data_03000870.data[1] = (u32)data_030028A0.destination;
                data_03000870.data[2] = (u32)data_030028A0.destination >> 16;
                data_03000870.data[3] = (u32)data_030028A0.remote_source;
                data_03000870.data[4] = (u32)data_030028A0.remote_source >> 16;
            }
            break;
        }
        /* The partner answered the header (0x08004864: bls 0x080048B4 into
         * the next case): start sending as in phases 14 and 16. */
        /* fall through */
    case 14:
    case 16:
        if (cmd == 14 || cmd == 20 || cmd == 12 || cmd == 13) {
            data_03002B40 = 0;
            data_03000870.arg = data_030028A0.send_counter++;
            if (data_030028A0.send_count - data_030028A0.send_position > 6)
                n = 6;
            else {
                n = data_030028A0.send_count - data_030028A0.send_position;
                data_030028A0.repeat =
                    data_030028A0.receive_chunks + 2 - data_030028A0.receive_counter;
                data_030028A0.phase = 20;
            }
            for (i = 0; i < n; i++)
                data_03000870.data[i] = data_030028A0.source[data_030028A0.send_position++];
            sum = 0;
            for (i = 0; i < 6; i++) {
                sum += data_03000870.data[i];
                sum += data_03000870.data[i] >> 8;
            }
            data_03000870.header = (sum << 8) | 14;
        } else if (data_03002B40++ > 70) {
            data_03002B40 = 0;
            data_03002B64++;
            data_030028A0.receive_counter = 0;
            data_030028A0.receive_position = 0;
            data_030028A0.repeat = 0;
            data_03000870.header = ((data_030028A0.id & 7) << 5) | 15;
            return 1;
        } else
            data_03000870.header = 13;
        break;
    case 15:
        data_03002B40 = 0;
        data_03000870.arg = data_030028A0.send_counter++;
        if (data_030028A0.send_count - data_030028A0.send_position > 6)
            n = 6;
        else {
            n = data_030028A0.send_count - data_030028A0.send_position;
            /* Overwritten below, and the ROM keeps both stores (movs #0x14;
             * strb at 0x08004A2E-0x08004A30, strb #0x0E at 0x08004A8C): the
             * send step of phases 14 and 16 without the command test and
             * the repeat count, ending in phase 14.  Harmless: phase 14 sends
             * an empty last chunk in a later frame and then moves to 20. */
            data_030028A0.phase = 20;
        }
        for (i = 0; i < n; i++)
            data_03000870.data[i] = data_030028A0.source[data_030028A0.send_position++];
        sum = 0;
        for (i = 0; i < 6; i++) {
            sum += data_03000870.data[i];
            sum += data_03000870.data[i] >> 8;
        }
        data_03000870.header = (sum << 8) | 14;
        data_030028A0.phase = 14;
        break;
    }
    data_03000870.header |= (data_030028A0.id & 7) << 5;
    return 1;
}
