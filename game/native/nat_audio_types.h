/*
 * nat_audio_types.h -- small records of the audio code that the state model has no struct for (lane r1-U5-pointers-audio-core).
 * They are views with the N64 layout of a sub-record that sits inside a model record: the control inputs of a voice (now VoiceState.input[]),
 * the layer state of a sound. A converted function takes a pointer to one; the thunks of the harness fill them from the image
 * (nat_view.h). Whether the native storage the sub-record sits in has the same members in the same order is not checked.
 */
#ifndef NAT_AUDIO_TYPES_H
#define NAT_AUDIO_TYPES_H
#include "pp_rt.h"
#include "native/types.h"

typedef heap_8010FC80_1920 CodebookNode;       /* a node of the ADPCM codebook cache (hw_codebook_*) */
typedef heap_8010FC80_6144 SampleCacheLine;    /* a 0x600-byte line of the sample cache (hw_sample_cache_*) */

/* the control inputs of a voice (ControlInput, ControlSource) are records of the state model (VoiceState.input[9], native/types.h) */

/* the layer state of a sound: the layer index and four -2.0 sentinels (20 bytes inside the sound record) */
typedef struct SndLayerState {
    s32 layer;
    f32 value[4];
} SndLayerState;

/* where a byte range of a streamed sample can be read (AudioPieces: up to two RAM pieces {address, length}, 12 bytes: the two addresses, then the two u16
 * lengths) is a struct of the model since round 4 (heap_types.spec: the pieces of an AudioCmd, native/types.h) */
#endif
