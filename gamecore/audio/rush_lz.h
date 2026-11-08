/* gamecore/audio/rush_lz.h — the game's LZ codec (ROM file load type 1).
 *
 * func_80004AFC (boot segment, 596 bytes), reached from the file loader
 * func_80097164 via func_80002660 when the per-file type table at
 * 0x80123564 says 1. Used for the MusyX group (proj/pool/sdir = ROM files
 * 6/7/8), the 12 songs (files 10..21) and ~40 other files.
 * See docs/046-audio.md for format + validation.
 */
#ifndef GAMECORE_AUDIO_RUSH_LZ_H
#define GAMECORE_AUDIO_RUSH_LZ_H

#include "../core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Decompress src[0..src_len) into dst (capacity dst_cap).
 * Returns the number of bytes written (what func_80004AFC returns: dst
 * pointer at the end marker minus dst start), or a negative error:
 *   -1 input exhausted before the end marker (the ROM code would keep
 *      streaming cartridge bytes; a bounded buffer cannot)
 *   -2 output would exceed dst_cap
 *   -3 back-reference before the start of dst (ROM code reads whatever
 *      precedes dst in RDRAM; refused here)                              */
s32 rush_lz_decompress(const u8* src, u32 src_len, u8* dst, u32 dst_cap);

#ifdef __cplusplus
}
#endif
#endif
