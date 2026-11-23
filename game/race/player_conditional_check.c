/*
 * player_conditional_check — releases or frees a player's sound.
 *
 * If arg1 is nonzero it releases the voice of the sound handle at arg0
 * (voice_release); otherwise it frees the sound (snd_free). Then it resets the
 * sound layer state (snd_layer_state_init) for that player.
 *
 * ROM: 0x800D54E0 (68 bytes)
 *
 * Native: the layer is a SndLayerRef (audio/snd_layer.h): the references to the five members of the model that hold the sound handle and the four values.
 * The registry thunk opens a window over the five words at the address the caller names (native/nat_buf.h), releases or frees its handle and writes the reset
 * words into it; closing the window writes the effect back.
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

/* big-endian word of the window the registry thunk opens over a layer's 20 bytes */
static void window_put_be32(u8 *table, u32 off, u32 v)
{
    table[off] = (u8)(v >> 24);
    table[off + 1] = (u8)(v >> 16);
    table[off + 2] = (u8)(v >> 8);
    table[off + 3] = (u8)v;
}

/* the harness entry: a layer given as the address of its five words; its handle is released or freed and the words are reset as the native layer is */
