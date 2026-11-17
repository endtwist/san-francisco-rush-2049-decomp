/*
 * controller_and_player_input_clear — clears the per-player audio state.
 *
 * Calls controller_input_state_clear, then for each player (count in the s16 at 0x8014A108)
 * zeroes the words at +4, +8 and +12 and the floats at +16 and +20 of the
 * 76-byte record at 0x8014A118.
 *
 * ROM: 0x800B6138 (112 bytes)
 */
#include "pp_rt.h"

void pp_controller_and_player_input_clear(void);

/* controller_and_player_input_clear @ 0x800B6138 */
void pp_controller_and_player_input_clear(void)
{
    {
        u32 var_v0;
        s32 var_v1;
        pp_call_v(0x800B6024u, "", "controller_input_state_clear", 0);
        var_v0 = 0x8014A118u;
        var_v1 = 0;
        if (pp_ld_s16(0x8014A108u) > 0)
            {
                do
                    {
                        pp_st_s32(var_v0 + 8 * 1u, 0);
                        pp_st_s32(var_v0 + 4 * 1u, 0);
                        pp_st_s32(var_v0 + 12 * 1u, 0);
                        pp_st_f32(var_v0 + 16 * 1u, 0.0f);
                        pp_st_f32(var_v0 + 20 * 1u, 0.0f);
                        var_v1 = var_v1 + 1;
                        var_v0 += 76 * 1u;
                    }
                while (var_v1 < pp_ld_s16(0x8014A108u));
            }
    }
}

PPRet pp_thunk_controller_and_player_input_clear(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_controller_and_player_input_clear();
    return r;
}
const PPPortInfo pp_info_controller_and_player_input_clear = { "controller_and_player_input_clear", 0x800B6138u, "", 'v', 32, pp_thunk_controller_and_player_input_clear, 'g' };
