/*
 * track_blob.h -- reads and writes of the loaded track blob (the route resource: checkpoint header, road sections, point runs, AI paths).
 *
 * The blob is the byte run the resource slot keeps (track_blob, big-endian on disk). The readers take a byte offset into it and decode
 * big-endian values; they are the only place that turns an offset into a read of the blob, so gate_table_load and road_data_load name fields
 * and offsets. Where the original stores the address of a place of the blob (in the blob itself or in the state), track_blob_origin gives
 * that value: the original's address of the byte (heap_payload_origin, the blob is a heap payload).
 */
#ifndef TRACK_BLOB_H
#define TRACK_BLOB_H
#include <string.h>
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_heap.h"

static inline u8 track_blob_u8(u32 at)
{
    return track_blob[at];
}

static inline u16 track_blob_u16(u32 at)
{
    return (u16)((track_blob[at] << 8) | track_blob[at + 1u]);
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

static inline f32 track_blob_f32(u32 at)
{
    u32 bits = track_blob_u32(at);
    f32 value;

    memcpy(&value, &bits, sizeof value);
    return value;
}

/* stores a byte at any position of the blob */
static inline void track_blob_put_u8(u32 at, u8 value)
{
    track_blob[at] = value;
}

/* stores a big-endian halfword at any position of the blob */
static inline void track_blob_put_s16(u32 at, s16 value)
{
    track_blob_put_u8(at, (u8)((u16)value >> 8));
    track_blob_put_u8(at + 1u, (u8)value);
}

/* stores a big-endian word at a 4-aligned position of the blob */
static inline void track_blob_set_word(u32 at, u32 value)
{
    if (at & 3u)
        pp_fault("unaligned blob word", at);
    track_blob[at] = (u8)(value >> 24);
    track_blob[at + 1u] = (u8)(value >> 16);
    track_blob[at + 2u] = (u8)(value >> 8);
    track_blob[at + 3u] = (u8)value;
}

/* the original's address of blob offset `at` (what it stores where it keeps a place of the blob) */
static inline u32 track_blob_origin(u32 at)
{
    return heap_payload_origin(track_blob + at);
}

#endif
