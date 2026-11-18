/*
 * synth_mcmd_age_cnt_speed — SoundMacro command 0x38 (AGECNT_SPEED): sets
 * how fast the age counter runs down (offset 0x2C) to the counter divided by
 * the given time, or 0 if the time is 0.
 *
 * ROM: 0x8002245C (84 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

u8 pp_synth_mcmd_age_cnt_speed(VoiceState *state, cmd_t *command);

/* The age counter is 24.8 fixed point; the speed is its whole part divided by the command's time. */
u8 pp_synth_mcmd_age_cnt_speed(VoiceState *state, cmd_t *command)
{
    u32 divisor = command->unk_4;
    if (divisor != 0)
        state->age_speed = (u16)pp_div_u32(state->age_count >> 8, divisor);
    else
        state->age_speed = 0;
    return 0;
}

PPRet pp_thunk_synth_mcmd_age_cnt_speed(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_age_cnt_speed((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_age_cnt_speed = { "synth_mcmd_age_cnt_speed", 0x8002245Cu, "ii", 'i', 8, pp_thunk_synth_mcmd_age_cnt_speed, 'g' };
