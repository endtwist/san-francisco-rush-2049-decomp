/*
 * input_and_ctrl_configs_reset — resets the controller profiles to the default.
 *
 * Calls input_init, builds the default profile at 0x8013C228
 * (profile_controls_default) and copies its 10 bytes into each of the four
 * profile slots from 0x8013C068 to 0x8013C090.
 *
 * ROM: 0x800EE820 (108 bytes)
 */
#include "pp_rt.h"

void pp_input_and_ctrl_configs_reset(void);

/* input_and_ctrl_configs_reset @ 0x800EE820 */
void pp_input_and_ctrl_configs_reset(void)
{
    {
        u32 var_s0;
        pp_call_v(0x800E7038u, "", "input_init", 0);
        pp_call_v(0x800C77C4u, "i", "profile_controls_default", 1, pp_ai(0x8013C228u));
        do
            {
                var_s0 = 0x8013C068u;
                do
                    {
                        (s32)pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(var_s0), pp_ai(0x8013C228u), pp_ai(10));
                        var_s0 += 10 * 1u;
                    }
                while (var_s0 != 0x8013C090u);
            }
        while (0);
    }
}

PPRet pp_thunk_input_and_ctrl_configs_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_and_ctrl_configs_reset();
    return r;
}
const PPPortInfo pp_info_input_and_ctrl_configs_reset = { "input_and_ctrl_configs_reset", 0x800EE820u, "", 'v', 32, pp_thunk_input_and_ctrl_configs_reset, 'g' };
