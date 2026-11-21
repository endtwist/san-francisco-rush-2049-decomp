/*
 * nat_audio_types.h -- small records of the audio code that the state model has no struct for (lane r1-U5-pointers-audio-core).
 * They are views with the N64 layout of a sub-record that sits inside a model record: the control inputs of a voice (VoiceState.inputN_*),
 * the layer state of a sound. A converted function takes a pointer to one; the thunks of the harness fill them from the image
 * (nat_view.h). Whether the native storage the sub-record sits in has the same members in the same order is not checked.
 */
#ifndef NAT_AUDIO_TYPES_H
#define NAT_AUDIO_TYPES_H
#include "pp_rt.h"

/* a control input of a voice: up to four sources (controller, how it combines with the value so far, scale in 1/256) and their count;
 * 18 bytes in the voice record */
typedef struct ControlSource {
    u8 controller;
    u8 combine;
    s16 scale;
} ControlSource;

typedef struct ControlInput {
    ControlSource source[4];
    u8 count;
} ControlInput;

/* the layer state of a sound: the layer index and four -2.0 sentinels (20 bytes inside the sound record) */
typedef struct SndLayerState {
    s32 layer;
    f32 value[4];
} SndLayerState;

/* where a byte range of a streamed sample can be read (AudioPieces: up to two RAM pieces {address, length}, 12 bytes: the two addresses, then the two u16
 * lengths) is a struct of the model since round 4 (heap_types.spec: the pieces of an AudioCmd, native/types.h) */
#endif
