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
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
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
PPRet pp_thunk_player_conditional_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        NatWin w;
        u8 *layer = nat_win_open(&w, a[0].v.i, 20);
        s32 handle;
        int i;

        nat_win_map(&w);
        handle = (s32)nat_be32(layer, 0);
        if ((s32)a[1].v.i != 0)
            pp_voice_release(handle);
        else
            pp_snd_free(handle);
        window_put_be32(layer, 0, 0xFFFFFFFFu);
        for (i = 0; i < 4; i++)
            window_put_be32(layer, 4u + (u32)i * 4u, 0xC0000000u);
        nat_win_unmap(&w);
        nat_win_close(&w);
    }
    return r;
}
const PPPortInfo pp_info_player_conditional_check = { "player_conditional_check", 0x800D54E0u, "ii", 'v', 32, pp_thunk_player_conditional_check, 'g' };
