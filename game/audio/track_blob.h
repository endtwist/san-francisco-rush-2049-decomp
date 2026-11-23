/*
 * track_blob.h -- reads of the loaded track blob (the route resource: checkpoint header, road sections, point runs, AI paths).
 *
 * The blob is a byte run the resource slot keeps; the state holds its address (track_blob) and the format keeps address words of its own.
 * The readers take the byte position `at` (track_blob plus an offset) and decode big-endian values; they are the only place that turns a
 * position into a read of the blob, so gate_table_load and road_data_load name fields and offsets, not addresses.
 */
#ifndef TRACK_BLOB_H
#define TRACK_BLOB_H
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

static inline u32 track_blob_word(u32 at)
{
    return nat_peek_u32(at & ~3u);
}

static inline u16 track_blob_u16(u32 at)
{
    return (u16)(track_blob_word(at) >> ((2u - (at & 2u)) * 8u));
}

/* a word at any halfword-aligned position (the lists of the blob follow 6-byte point runs) */
static inline u32 track_blob_u32(u32 at)
{
    return ((u32)track_blob_u16(at) << 16) | track_blob_u16(at + 2u);
}

static inline s16 track_blob_s16(u32 at)
{
    return (s16)track_blob_u16(at);
}

static inline u8 track_blob_u8(u32 at)
{
    return (u8)(track_blob_word(at) >> ((3u - (at & 3u)) * 8u));
}

static inline f32 track_blob_f32(u32 at)
{
    u32 bits = track_blob_u32(at);
    f32 value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

/* stores a word at a 4-aligned position of the blob */
static inline void track_blob_set_word(u32 at, u32 value)
{
    if (at & 3u)
        pp_fault("unaligned blob word", at);
    nat_poke_u32(at, value);
}

#endif
