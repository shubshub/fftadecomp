#include "ffta.h"

/* Complete [0x080223B4, 0x080224E8): 308 bytes, 142 instructions.
 * Runs the decoder's current token and reads the next one; 0 when the output
 * is full. */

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

/* A handler returns a byte: the ROM narrows its result before the test (lsls
 * r0, r0, #24 at 0x080223BE). */
extern u8 func_08022748(Decoder *decoder);
extern u8 func_08022770(Decoder *decoder);
extern u8 func_08022794(Decoder *decoder);
extern u8 func_080227BC(Decoder *decoder);

/* Reads one token: stores where the next one starts, the token's length and,
 * for a back-reference, its distance, and returns the handler that writes the
 * token's bytes.  The ROM has it inlined four times: from 0x080222A2 in
 * func_08022298 (src/08022298.c), 0x080223D6, 0x080224F4 and 0x08022626. */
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

u8 func_080223B4(Decoder *decoder)
{
    if (!decoder->handler(decoder))
    {
        s32 remaining = decoder->remaining - decoder->length;

        if (remaining <= 0)
            return 0;
        decoder->remaining = remaining;
        decoder->handler = read_token(decoder->input, &decoder->input, &decoder->length, &decoder->distance);
    }
    return 1;
}
