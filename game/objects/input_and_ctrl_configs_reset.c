/*
 * input_and_ctrl_configs_reset — resets the controller profiles to the default.
 *
 * Calls input_init, builds the default profile at default_controls
 * (profile_controls_default) and copies its 10 bytes into each of the four
 * profile slots from ctrl_config to snd_pool_param_b.
 *
 * ROM: 0x800EE820 (108 bytes)
 */
#include "native/types.h"
void pp_profile_controls_default(s8 *controls);
void pp_input_init(void);

void pp_input_and_ctrl_configs_reset(void);

void pp_input_and_ctrl_configs_reset(void)
{
    s32 i;

    pp_input_init();
    pp_profile_controls_default((s8 *)default_controls);
    for (i = 0; i < 4; i++)
        memcpy(ctrl_config[i].values, default_controls, 10);
}
