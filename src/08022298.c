#include "ffta.h"

typedef struct Decoder Decoder;
typedef u8 (*DecoderHandler)(Decoder *decoder);

struct Decoder {
    const u8 *input;
    u8 *output;
    s32 remaining;
    u32 length;
    u32 distance;
    DecoderHandler handler;
};

extern u8 func_08022748(Decoder *decoder);
extern u8 func_08022770(Decoder *decoder);
extern u8 func_08022794(Decoder *decoder);
extern u8 func_080227BC(Decoder *decoder);

/* Reads one token: stores where the next one starts, the token's length and,
 * for a back-reference, its distance, and returns the handler that writes the
 * token's bytes.  The ROM holds this block four times: from 0x080222A2 here,
 * 0x080223D6, 0x080224F4 and 0x08022626. */
static inline DecoderHandler read_token(const u8 *cursor, const u8 **input, u32 *length, u32 *distance)
{
    u8 header = *cursor;
    DecoderHandler handler;

    if (header & 0x80)
    {
        u16 offset;

        *length = ((header & 0x7F) >> 2) + 3;
        offset = *++cursor;
        offset |= (header & 1) ? 0x100 : 0;
        offset |= (header & 2) ? 0x200 : 0;
        *distance = offset + 1;
        cursor++;
        *input = cursor;
        handler = func_08022748;
    }
    else if (header & 0x40)
    {
        *length = (header & 0x3F) + 1;
        cursor++;
        *input = cursor;
        handler = func_080227BC;
    }
    else if (header & 0x20)
    {
        *length = (header & 0x1F) + 2;
        cursor++;
        *input = cursor;
        handler = func_08022770;
    }
    else if (header & 0x10)
    {
        u32 next;

        next = *++cursor;
        *length = ((header & 0xF) | ((next >> 2) & 0xF0)) + 4;
        *distance = (((next & 0x3F) << 8) | *++cursor) + 1;
        cursor++;
        *input = cursor;
        handler = func_08022748;
    }
    else if (header == 2)
    {
        *length = *++cursor + 3;
        cursor++;
        *input = cursor;
        handler = func_08022770;
    }
    else if (header == 0)
    {
        *length = *++cursor + 5;
        cursor++;
        *distance = (*(const u16 *)cursor + 1) & 0xFFFF;
        cursor += 2;
        *input = cursor;
        handler = func_08022748;
    }
    else if (header == 1)
    {
        *length = *++cursor + 3;
        cursor++;
        *input = cursor;
        handler = func_08022794;
    }
    else
        handler = 0;

    return handler;
}

/* Complete [0x08022298, 0x080223B2): 282 bytes, 129 instructions.
 * Starts a decoder on a compressed stream and decodes its first token. */
void func_08022298(Decoder *decoder, u8 *output, const u8 *input, s32 size)
{
    decoder->input = input;
    decoder->output = output;
    decoder->remaining = size;
    decoder->handler = read_token(decoder->input, &decoder->input, &decoder->length, &decoder->distance);
}
