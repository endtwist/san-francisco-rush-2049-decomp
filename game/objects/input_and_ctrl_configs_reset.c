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
#include "native/types.h"
#include "native/nat.h"
void pp_profile_controls_default(s8 *controls);
void pp_input_init(void);

void pp_input_and_ctrl_configs_reset(void);

/* input_and_ctrl_configs_reset @ 0x800EE820 */
void pp_input_and_ctrl_configs_reset(void)
{
    s32 i;

    pp_input_init();
    pp_profile_controls_default((s8 *)default_controls);
    for (i = 0; i < 4; i++)
        memcpy(ctrl_config[i].values, default_controls, 10);
}

PPRet pp_thunk_input_and_ctrl_configs_reset(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_input_and_ctrl_configs_reset();
    return r;
}
const PPPortInfo pp_info_input_and_ctrl_configs_reset = { "input_and_ctrl_configs_reset", 0x800EE820u, "", 'v', 32, pp_thunk_input_and_ctrl_configs_reset, 'g' };
