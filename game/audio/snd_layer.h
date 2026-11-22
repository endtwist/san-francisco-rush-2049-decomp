/*
 * snd_layer.h -- the layer states of the car sounds as typed references.
 *
 * A layer state is the sound handle (-1: no layer) and four values (-2.0: unset). The model holds them as members of three records: the two engine
 * layers and the extra layer of a sound set (arr_80140420_t), the wheel layer (arr_80140640_t) and the three impact layers (layers_t). A SndLayerRef
 * names the five members of one layer, so a caller resets or stops a layer without an address.
 */
#ifndef GAME_AUDIO_SND_LAYER_H
#define GAME_AUDIO_SND_LAYER_H

#include "native/types.h"

typedef struct SndLayerRef {
    s32 *handle;
    f32 *value[4];
} SndLayerRef;

/* snd_layer_state_init (0x800D54BC): no layer yet, every value unset */
static inline void snd_layer_reset(SndLayerRef layer)
{
    int i;

    *layer.handle = -1;
    for (i = 0; i < 4; i++)
        *layer.value[i] = -2.0f;
}

/* engine layer i (0 or 1) of a sound set */
static inline SndLayerRef snd_layer_engine(arr_80140420_t *set, int i)
{
    SndLayerRef r = { &set->handle[i], { &set->level[i], &set->style[i], &set->value2[i], &set->value3[i] } };

    return r;
}

/* the extra layer of a sound set */
static inline SndLayerRef snd_layer_extra(arr_80140420_t *set)
{
    SndLayerRef r = { &set->extra_handle, { &set->extra_value[0], &set->extra_value[1], &set->extra_value[2], &set->extra_value[3] } };

    return r;
}

/* the wheel layer */
static inline SndLayerRef snd_layer_wheel(arr_80140640_t *w)
{
    SndLayerRef r = { &w->handle, { &w->level, &w->style, &w->value2, &w->value3 } };

    return r;
}

/* impact layer i (0 to 2) */
static inline SndLayerRef snd_layer_impact(layers_t *l, int i)
{
    SndLayerRef r = { &l->handle[i], { &l->level[i], &l->style[i], &l->value2[i], &l->value3[i] } };

    return r;
}

#endif
