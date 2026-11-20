/*
 * nat_seq.h -- the sequencer's request records as native structs (round 3, U3-pointers-audio).
 *
 * SequenceOptions is the record sndSeqPlayEx / seqPlaySong / seqStartPlay take (flags, the track mask, speed, a volume fade, a
 * track-to-group map, a start-paused request): the caller builds it (a static record of the game, or the frame of seqCrossFade) and the
 * engine only reads it. In the game it is big-endian bytes at an N64 address; the struct below is its native form, filled by
 * nat_seq_options_view() (the endianness lives in this loader). The map and the fade group list are byte runs of the caller's data and
 * stay `const u8 *`.
 *
 * SequenceRequest is the 40-byte crossfade request that a SequenceContext keeps (members request_* .. flags of the model, N64 +4040 ..
 * +4079); seqCrossFade takes one. Its native form carries the pad members too, because the original copied all 40 bytes.
 *
 * The *_view helpers are thunk glue for the diffcheck harness (they read the record from the image of the case); at the switch the
 * callers hand the structs over directly.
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

typedef struct SequenceRequest {
    u32 identifier;
    u16 duration;
    u16 pad06;
    u32 next_identifier;
    u16 next_duration;
    u16 pad0E;
    u32 stream;
    u16 group;
    u16 program;
    u8 channel;
    u8 pad19[3];
    u32 first;
    u32 second;
    u16 value;
    u8 flags;
    u8 pad27;
} SequenceRequest;

#ifdef MUSYX_NATIVE_RES_H
/* the options record at an N64 address (NULL for 0) as a native struct; the record is registered at its address so that nat_map_n64
 * of the pointer gives the address back (the callee calls the function makes take it) */
static inline const SequenceOptions *nat_seq_options_view(u32 n64)
{
    SequenceOptions *o;
    u32 map, fade;
    if (n64 == 0)
        return NULL;
    o = (SequenceOptions *)calloc(1, sizeof *o);
    o->flags = nt_rd32(n64);
    o->enabled[0] = nt_rd32(n64 + 4);
    o->enabled[1] = nt_rd32(n64 + 8);
    o->speed = nt_rd16(n64 + 12);
    o->fade_time = nt_rd16(n64 + 14);
    o->volume = nt_rd8(n64 + 16);
    o->map_count = nt_rd8(n64 + 18);
    map = nt_rd32(n64 + 20);
    o->map = map ? mxr_ptr(map) : NULL;
    o->fade_count = nt_rd8(n64 + 24);
    fade = nt_rd32(n64 + 28);
    o->fade_groups = fade ? mxr_ptr(fade) : NULL;
    nat_foreign_add(n64, sizeof *o, o, sizeof *o, 0, 0, "sequence options");
    return o;
}
#endif

/* the request at an N64 address as a native struct (a copy; the function only reads it) */
static inline const SequenceRequest *nat_seq_request_view(u32 n64)
{
    SequenceRequest *q;
    if (n64 == 0)
        return NULL;
    q = (SequenceRequest *)calloc(1, sizeof *q);
    q->identifier = nt_rd32(n64 + 0);
    q->duration = nt_rd16(n64 + 4);
    q->pad06 = nt_rd16(n64 + 6);
    q->next_identifier = nt_rd32(n64 + 8);
    q->next_duration = nt_rd16(n64 + 12);
    q->pad0E = nt_rd16(n64 + 14);
    q->stream = nt_rd32(n64 + 16);
    q->group = nt_rd16(n64 + 20);
    q->program = nt_rd16(n64 + 22);
    q->channel = nt_rd8(n64 + 24);
    q->pad19[0] = nt_rd8(n64 + 25);
    q->pad19[1] = nt_rd8(n64 + 26);
    q->pad19[2] = nt_rd8(n64 + 27);
    q->first = nt_rd32(n64 + 28);
    q->second = nt_rd32(n64 + 32);
    q->value = nt_rd16(n64 + 36);
    q->flags = nt_rd8(n64 + 38);
    q->pad27 = nt_rd8(n64 + 39);
    return q;
}
#endif
