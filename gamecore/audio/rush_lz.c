/* gamecore/audio/rush_lz.c
 *
 * func_80004AFC  ROM boot segment, vram 0x80004AFC, size 0x254 (596 B)
 * source: hand decompiled from the MIPS (disassembly of the de-swapped RDRAM
 *         dump /tmp/m64ctl/rdram_menu.bin, identical bytes in the ROM boot
 *         segment); tier T1.
 * validation: gamecore/audio/test.sh
 *   - fixtures/pool.lz (ROM file 7 bytes) decompresses byte-exact to
 *     fixtures/pool_rdram.bin (de-swapped RDRAM 0x801A2260..+0x30F8 from the
 *     menu dump: the MusyX pool as the game loaded it);
 *   - fixtures/sdir.lz / proj.lz match their RDRAM images except the fields
 *     the MusyX driver patches after load (documented masks in the test);
 *   - with the ROM present: every type-1 file of the 183-entry ROM file table
 *     decompresses to exactly the size in the ROM's size table 0x8002E580.
 *
 * Original control flow (registers in brackets):
 *   [t0] bytes left in the current 0x1000-byte DMA window; when it reaches 0
 *        func_80004A10 waits for the in-flight PI DMA, flips the double
 *        buffer 0x80084A50/0x80085A50 and queues the next 0x1000 ROM bytes.
 *   [a1] flag bits left, [a2] flag byte (consumed LSB first, srl 1 per item)
 *   bit 1: copy one literal byte.
 *   bit 0: read b0, b1;  dist = ((b0 & 0xF0) << 4) + b1, masked 0xFFF;
 *          cnt = b0 & 0x0F;  dist == 0 && cnt == 0 -> end (drain the last
 *          DMA message, return dst_end - dst_start);
 *          else copy cnt + 2 bytes from dst - dist (byte by byte, so
 *          overlapping runs repeat).
 * Host version: the streamed DMA window is replaced by a bounded memory
 * read (same byte order), so func_80004A10 has no counterpart here.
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
