/*
 * player_conditional_check — releases or frees a player's sound.
 *
 * If arg1 is nonzero it releases the voice of the sound handle at arg0
 * (voice_release); otherwise it frees the sound (snd_free). Then it resets the
 * sound layer state (snd_layer_state_init) for that player.
 *
 * ROM: 0x800D54E0 (68 bytes)
 */
#include "pp_rt.h"

void pp_player_conditional_check(u32 arg0, s32 arg1);

void pp_player_conditional_check(u32 arg0, s32 arg1)
{
    {
        if (arg1 != 0)
            {
                pp_call_v(0x800BF024u, "i", "voice_release", 1, pp_ai((u32)pp_ld_s32(arg0)));
            }
        else
            {
                pp_call_v(0x80091C04u, "i", "snd_free", 1, pp_ai((u32)pp_ld_s32(arg0)));
            }
        pp_call_v(0x800D54BCu, "i", "snd_layer_state_init", 1, pp_ai(arg0));
    }
}

PPRet pp_thunk_player_conditional_check(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_player_conditional_check(a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_player_conditional_check = { "player_conditional_check", 0x800D54E0u, "ii", 'v', 32, pp_thunk_player_conditional_check, 'g' };
