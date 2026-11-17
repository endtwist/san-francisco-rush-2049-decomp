/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : player_conditional_call
 *   ROM addr : 0x800D54BC   size: 36 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/player_conditional_call.c (byte-matched; lock src/blob/player_conditional_call.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/audio/snd_layer_state_init.c (see docs/058). */
#include "pp_rt.h"

void pp_snd_layer_state_init(u32 arg0);

/* player_conditional_call @ 0x800D54BC: mechanically ported by port.py */
void pp_snd_layer_state_init(u32 arg0)
{
    {
        pp_st_s32(arg0 + 0 * 1u, -1);
        pp_st_f32(arg0 + 4 * 1u, -2.0f);
        pp_st_f32(arg0 + 8 * 1u, -2.0f);
        pp_st_f32(arg0 + 12 * 1u, -2.0f);
        pp_st_f32(arg0 + 16 * 1u, -2.0f);
    }
}

PPRet pp_thunk_snd_layer_state_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_snd_layer_state_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_snd_layer_state_init = { "snd_layer_state_init", 0x800D54BCu, "i", 'v', 32, pp_thunk_snd_layer_state_init, 'g' };
