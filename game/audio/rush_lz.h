/*
 * rush_lz.h — the game's LZ codec (ROM file load type 1).
 *
 * The ROM routine at 0x80004AFC (boot segment, 596 bytes) is reached from the
 * file loader res_load via 0x80002660 when the per-file type table at
 * 0x80123564 says 1. It is used for the MusyX group (proj, pool and sdir,
 * ROM files 6, 7 and 8), the 12 songs (files 10..21) and about 40 other files.
 *
 * ROM: 0x80004AFC (596 bytes)  rush_lz_decompress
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
 *      precedes dst in main memory; refused here)                              */
s32 rush_lz_decompress(const u8* src, u32 src_len, u8* dst, u32 dst_cap);

#ifdef __cplusplus
}
#endif
#endif
