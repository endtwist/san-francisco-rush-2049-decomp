/*
 * player_conditional_check — releases or frees a player's sound.
 *
 * If arg1 is nonzero it releases the voice of the sound handle at arg0
 * (voice_release); otherwise it frees the sound (snd_free). Then it resets the
 * sound layer state (snd_layer_state_init) for that player.
 *
 * ROM: 0x800D54E0 (68 bytes)
 *
 * Native: the layer is a 20-byte run in the game's byte order (the sound handle, then the four value words of native/nat_audio_types.h's SndLayerState): the model
 * holds the layers as scattered members, so the thunk opens a window over the five words at the address the caller names (native/nat_buf.h) and maps it to that
 * address for the callee call below (snd_layer_state_init, still called through the registry); closing the window writes the callee's effect back.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_buf.h"
#include "native/nat_str.h"
#include "rom_calls.h"

void pp_player_conditional_check(const u8 *layer, s32 arg1);

void pp_player_conditional_check(const u8 *layer, s32 arg1)
{
    s32 handle = (s32)nat_be32(layer, 0);

    if (arg1 != 0) {
        voice_release(handle);
    } else {
        snd_free(handle);
    }
    snd_layer_state_init(nat_map_n64(layer));
}

PPRet pp_thunk_player_conditional_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        NatWin w;
        u8 *layer = nat_win_open(&w, a[0].v.i, 20);

        nat_win_map(&w);
        pp_player_conditional_check(layer, (s32)a[1].v.i);
        nat_win_unmap(&w);
        nat_win_close(&w);
    }
    return r;
}
const PPPortInfo pp_info_player_conditional_check = { "player_conditional_check", 0x800D54E0u, "ii", 'v', 32, pp_thunk_player_conditional_check, 'g' };
