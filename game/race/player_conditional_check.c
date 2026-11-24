/*
 * player_conditional_check — releases or frees a player's sound.
 *
 * If arg1 is nonzero it releases the voice of the sound handle at arg0 (voice_release); otherwise it frees the sound (snd_free). Then it resets the
 * sound layer state (snd_layer_state_init) for that player.
 *
 * ROM: 0x800D54E0 (68 bytes)
 *
 * Native: the layer is a SndLayerRef (audio/snd_layer.h): the references to the five members of the model that hold the sound handle and the four
 * values.
 */
#include "audio/snd_layer.h"

void pp_snd_free(s32 h);
void pp_voice_release(s32 h);
void pp_player_conditional_check(SndLayerRef layer, s32 arg1);

void pp_player_conditional_check(SndLayerRef layer, s32 arg1)
{
    s32 handle = *layer.handle;

    if (arg1 != 0) {
        pp_voice_release(handle);
    } else {
        pp_snd_free(handle);
    }
    snd_layer_reset(layer);
}
