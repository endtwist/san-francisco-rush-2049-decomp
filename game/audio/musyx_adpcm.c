/*
 * musyx_adpcm — decodes MusyX v1 ADPCM samples to 16-bit PCM.
 *
 * Loads a sample's big-endian codebook and decodes 32-sample frames, 64-sample
 * blocks and whole samples as laid out in musyx_adpcm.h. Each frame starts from
 * its two literal header samples and applies the predictor and shift named in
 * its first nibble pair; results are clamped to the s16 range.
 *
 * Library: MusyX v1 ADPCM decode (RSP microcode, replaced by host code)
 * ROM: none (C helper)
 */
#include "musyx_adpcm.h"

static s16 clamp16(s32 x)
{
    if (x < -32768) return -32768;
    if (x > 32767) return 32767;
    return (s16)x;
}

void musyx_load_codebook(const u8* b, s16 book[128])
{
    int i;
    for (i = 0; i < 128; i++) book[i] = (s16)((b[2 * i] << 8) | b[2 * i + 1]);
}

void musyx_decode_frame(const u8* hdr, const u8* nib, const s16 book[128], s16 out[32])
{
    s16 fr[32];
    const s16* b1 = &book[nib[0] & 0xF0];
    const s16* b2 = b1 + 8;
    unsigned rshift = nib[0] & 0x0F;
    int i, g;
    static const int start[4] = { 2, 8, 16, 24 };
    static const int count[4] = { 6, 8, 8, 8 };

    fr[0] = (s16)((hdr[0] << 8) | hdr[1]);
    fr[1] = (s16)((hdr[2] << 8) | hdr[3]);
    for (i = 1; i < 16; i++) {
        /* nibble placed in the top 4 bits of an s16, then arithmetic >> */
        fr[2 * i]     = (s16)((s16)((u16)(nib[i] & 0xF0) << 8) >> rshift);
        fr[2 * i + 1] = (s16)((s16)((u16)(nib[i] & 0x0F) << 12) >> rshift);
    }
    out[0] = fr[0];
    out[1] = fr[1];
    for (g = 0; g < 4; g++) {
        const s16* src = &fr[start[g]];
        s32 l1 = out[start[g] - 2];
        s32 l2 = out[start[g] - 1];
        for (i = 0; i < count[g]; i++) {
            /* int32 accumulator; products of s16 values fit, the sum wraps
             * like the reference (done in u32 to keep it defined in C) */
            u32 acc = (u32)(src[i] * 2048);
            int k;
            acc += (u32)(b1[i] * l1) + (u32)(b2[i] * l2);
            for (k = 0; k < i; k++) acc += (u32)(b2[k] * src[i - 1 - k]);
            out[start[g] + i] = clamp16((s32)acc >> 11);
        }
    }
}

void musyx_decode_block(const u8* blk, const s16 book[128], s16 out[64])
{
    musyx_decode_frame(blk + 0, blk + 8, book, out);
    musyx_decode_frame(blk + 4, blk + 24, book, out + 32);
}

int musyx_decode_sample(const u8* body, u32 body_len, u32 num_samples, s16* out)
{
    s16 book[128];
    s16 tmp[64];
    u32 nblocks = (num_samples + 63) / 64, b, done = 0;
    if (body_len < MUSYX_CODEBOOK_BYTES + nblocks * MUSYX_BLOCK_BYTES) return -1;
    musyx_load_codebook(body, book);
    for (b = 0; b < nblocks; b++) {
        u32 n = num_samples - done < 64 ? num_samples - done : 64;
        musyx_decode_block(body + MUSYX_CODEBOOK_BYTES + b * MUSYX_BLOCK_BYTES, book, tmp);
        memcpy(out + done, tmp, n * sizeof(s16));
        done += n;
    }
    return 0;
}
