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

u8 pp_synth_mcmd_age_cnt_speed(VoiceState *state, MacroCommand *command);

/* The age counter is 24.8 fixed point; the speed is its whole part divided by the command's time. */
u8 pp_synth_mcmd_age_cnt_speed(VoiceState *state, MacroCommand *command)
{
    u32 divisor = command->word1;
    if (divisor != 0)
        state->ageSpeed2C = (u16)pp_div_u32(state->age28 >> 8, divisor);
    else
        state->ageSpeed2C = 0;
    return 0;
}
