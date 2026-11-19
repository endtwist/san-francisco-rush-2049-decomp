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
#include "native/nat.h"
#include "native/nat_view.h"

/* the layer state of a sound: the layer index and four -2.0 sentinels (20 bytes inside the sound record) */
typedef struct SndLayerState {
    s32 layer;
    f32 value[4];
} SndLayerState;

void pp_snd_layer_state_init(SndLayerState *state);

/* snd_layer_state_init @ 0x800D54BC: no layer yet (-1), every value unset (-2.0) */
void pp_snd_layer_state_init(SndLayerState *state)
{
    state->layer = -1;
    state->value[0] = -2.0f;
    state->value[1] = -2.0f;
    state->value[2] = -2.0f;
    state->value[3] = -2.0f;
}

PPRet pp_thunk_snd_layer_state_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    SndLayerState state;
    u32 w[5];
    nat_u32_in(w, a[0].v.i, 5);
    memcpy(&state.layer, &w[0], 4);
    memcpy(state.value, &w[1], 16);
    pp_snd_layer_state_init(&state);
    memcpy(&w[0], &state.layer, 4);
    memcpy(&w[1], state.value, 16);
    nat_u32_out(w, a[0].v.i, 5);
    return r;
}
const PPPortInfo pp_info_snd_layer_state_init = { "snd_layer_state_init", 0x800D54BCu, "i", 'v', 32, pp_thunk_snd_layer_state_init, 'g' };
