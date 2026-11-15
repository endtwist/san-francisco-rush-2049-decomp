/* gamecore/audio/musyx_adpcm.h — MusyX v1 sample decoding (RSP side).
 *
 * Not a CPU function of the game: this is the ADPCM decode the MusyX v1
 * audio microcode (ucode text @0x8002A050, task type 2) performs on the
 * sample bytes the CPU streams from ROM file 9 ("samp"). Re-implemented from
 * the frame layout and the decode equations; checked bit-exact against
 * mupen64plus-rsp-hle's musyx.c (which rush-2049-recomp compared against the
 * game's own recompiled microcode) for all 195 samples, and end-to-end
 * against an emulator AI capture (docs/046-audio.md).
 *
 * Sample body layout (offset = sdir entry +0x04 into samp):
 *   +0x000 codebook: 128 x s16 BE = 8 predictors x { book1[8], book2[8] }
 *   +0x100 blocks of 40 bytes, 64 samples each:
 *          [hdrA 4][hdrB 4][nibA 16][nibB 16]
 *          hdr  = 2 literal s16 samples (frame restarts, no carried state)
 *          nib0 = predictor<<4 | rshift ; nib1..15 = 30 residual nibbles
 */
#ifndef GAMECORE_AUDIO_MUSYX_ADPCM_H
#define GAMECORE_AUDIO_MUSYX_ADPCM_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MUSYX_CODEBOOK_BYTES 0x100
#define MUSYX_BLOCK_BYTES    40
#define MUSYX_BLOCK_SAMPLES  64

/* Load the 128-entry codebook from big-endian bytes. */
void musyx_load_codebook(const u8* be_bytes, s16 book[128]);

/* Decode one 32-sample frame (hdr: 4 bytes, nib: 16 bytes). */
void musyx_decode_frame(const u8* hdr, const u8* nib, const s16 book[128], s16 out[32]);

/* Decode one 40-byte block into 64 samples. */
void musyx_decode_block(const u8* blk, const s16 book[128], s16 out[64]);

/* Decode a whole sample: body = codebook + blocks; writes num_samples
 * samples to out. Returns 0, or -1 if body_len is too short. */
int musyx_decode_sample(const u8* body, u32 body_len, u32 num_samples, s16* out);

#ifdef __cplusplus
}
#endif
#endif
