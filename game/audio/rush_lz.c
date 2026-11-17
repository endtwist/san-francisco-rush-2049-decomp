/*
 * rush_lz_decompress — decompresses the game's LZ format (ROM file load type 1).
 *
 * The input is a series of groups: one flag byte, then up to eight items, taken
 * least significant flag bit first. A 1 bit copies one literal byte. A 0 bit
 * reads two bytes b0 and b1: distance = (((b0 & 0xF0) << 4) + b1) & 0xFFF and
 * count = b0 & 0x0F. Distance 0 with count 0 ends the stream; otherwise
 * count + 2 bytes are copied from dst - distance, one at a time, so overlapping
 * runs repeat. Returns the number of bytes written, or a negative error (see
 * rush_lz.h).
 *
 * The ROM routine streams its input through a double-buffered 0x1000-byte PI DMA
 * window (buffers 0x80084A50 and 0x80085A50) and waits for the transfer in
 * flight with 0x80004A10 when the window runs out. This version reads a bounded
 * memory buffer instead, so that wait has no counterpart.
 *
 * ROM: 0x80004AFC (596 bytes)
 */
#include "rush_lz.h"

s32 rush_lz_decompress(const u8* src, u32 src_len, u8* dst, u32 dst_cap)
{
    u32 in = 0, out = 0;
    u32 flags = 0;
    s32 bits = 0;

    for (;;) {
        if (bits == 0) {
            if (in >= src_len) return -1;
            flags = src[in++];
            bits = 8;
        }
        bits--;
        if (flags & 1) {
            if (in >= src_len) return -1;
            if (out >= dst_cap) return -2;
            dst[out++] = src[in++];
        } else {
            u32 b0, b1, dist, cnt, i;
            if (in + 2 > src_len) return -1;
            b0 = src[in++];
            b1 = src[in++];
            dist = (((b0 & 0xF0u) << 4) + b1) & 0xFFFu;
            cnt = b0 & 0x0Fu;
            if (dist == 0 && cnt == 0) return (s32)out;
            if (dist == 0 || dist > out) return -3;
            if (out + cnt + 2 > dst_cap) return -2;
            for (i = 0; i < cnt + 2; i++) {
                dst[out] = dst[out - dist];
                out++;
            }
        }
        flags >>= 1;
    }
}
