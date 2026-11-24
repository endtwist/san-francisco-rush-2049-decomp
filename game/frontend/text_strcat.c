/*
 * text_strcat — appends a text string to another.
 *
 * If either string starts with 0xFF the result is a two-byte string (a one-byte operand is widened); otherwise it is a plain byte append. A one-byte
 * destination is widened through a 256-byte buffer: one longer than 255 characters is cut at 255 (the original overran its buffer). Returns the
 * destination.
 *
 * ROM: 0x800BE4F0 (436 bytes)
 */
#include "native/types.h"

u8 *pp_text_strcat(u8 *destination, const u8 *source)
{
    u8 buffer[256];     /* holds a one-byte destination while it is widened in place */
    u8 *ret;
    u8 *out;
    const u8 *in;
    u32 n;

    ret = destination;
    out = destination;
    in = source;
    if (*destination == 255 || *source == 255) {
        if (*destination == 255) {
            out++;
            while (out[0] != 0 || out[1] != 0) {
                out += 2;
            }
        } else {
            /* a one-byte destination: keep it in the buffer (at most 255 characters: the original wrote past its frame buffer beyond that), then rewrite it two bytes per character */
            for (n = 0; n != 255 && (buffer[n] = ret[n]) != 0; n++) {
            }
            buffer[n] = 0;
            *destination++ = 255;
            out = destination;
            for (n = 0; buffer[n] != 0; n++) {
                *out++ = 0;
                *out++ = buffer[n];
            }
        }
        if (*source == 255) {
            in++;
            while (in[0] != 0 || in[1] != 0) {
                *out++ = *in++;
                *out++ = *in++;
            }
        } else {
            while (*in) {
                *out++ = 0;
                *out++ = *in++;
            }
        }
        *out++ = 0;
        *out = 0;
    } else {
        while (*out) {
            out++;
        }
        while ((*out++ = *in++) != 0) {
        }
    }
    return ret;
}
