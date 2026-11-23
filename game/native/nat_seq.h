/*
 * nat_seq.h -- the sequencer's request records as native structs (round 3, U3-pointers-audio).
 *
 * SequenceOptions is the record sndSeqPlayEx / seqPlaySong / seqStartPlay take (flags, the track mask, speed, a volume fade, a
 * track-to-group map, a start-paused request): the caller builds it (a static record of the game, or the frame of seqCrossFade) and the
 * engine only reads it. In the game it is big-endian bytes at an N64 address; the struct below is its native form. The map and the fade group list are byte runs of the caller's data and
 * stay `const u8 *`.
 *
 * SequenceRequest (native/types.h) is the 40-byte crossfade request that a SequenceContext keeps (its `request` member); seqCrossFade takes one.
 */
#ifndef NAT_SEQ_H
#define NAT_SEQ_H
#include <stdlib.h>
#include "pp_rt.h"
#include "native/nat.h"
#include "native/nat_thunk.h"

typedef struct SequenceOptions {
    u32 flags;                  /* 1 track mask, 2 speed, 4 volume fade, 8 group map, 16 start paused */
    u32 enabled[2];             /* the 64-bit track mask */
    u16 speed;
    u16 fade_time;
    u8 volume;
    u8 map_count;
    const u8 *map;              /* map_count (track, group) byte pairs */
    u8 fade_count;
    const u8 *fade_groups;      /* fade_count group bytes */
} SequenceOptions;


#endif
