/*
 * synth_mcmd_stop_sample — SoundMacro command 0x11 (STOPSAMPLE): stops the
 * voice's hardware voice with hw_voice_quick_release().
 *
 * ROM: 0x80022A40 (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_hw_voice_quick_release(s32 index, u8 release);

u8 pp_synth_mcmd_stop_sample(VoiceState *state, cmd_t *command);

u8 pp_synth_mcmd_stop_sample(VoiceState *state, cmd_t *command)
{
    (void)command;
    pp_hw_voice_quick_release(state->identifier & 255, 1);
    return 0;
}

PPRet pp_thunk_synth_mcmd_stop_sample(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_stop_sample((VoiceState *)nat_ptr(a[0].v.i), (cmd_t *)nat_ptr(a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_stop_sample = { "synth_mcmd_stop_sample", 0x80022A40u, "ii", 'i', 8, pp_thunk_synth_mcmd_stop_sample, 'g' };
