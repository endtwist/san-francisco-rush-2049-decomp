/*
 * snd_layer_state_init — resets a 20-byte sound layer state.
 *
 * Stores -1 in the first word (no sound handle) and -2.0f in the four floats
 * that follow (-2.0 means "unchanged" in sound parameter updates). The callers
 * are car_sounds_start for the engine and wheel layer states.
 *
 * ROM: 0x800D54BC (36 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "audio/snd_layer.h"

void pp_snd_layer_state_init(SndLayerRef layer);

/* snd_layer_state_init @ 0x800D54BC: no layer yet (-1), every value unset (-2.0); the layer is the members of one record of the model */
void pp_snd_layer_state_init(SndLayerRef layer)
{
    snd_layer_reset(layer);
}
