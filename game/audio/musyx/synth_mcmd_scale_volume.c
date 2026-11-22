/*
 * synth_mcmd_scale_volume — SoundMacro command 0x0D (SCALEVOLUME): sets the
 * voice volume to scale * (current volume, or the original volume if the
 * command says so) / 128 plus an offset, limited to 0x7F0000 and passed
 * through the volume curve named in the command (synth_volume_curve()).
 *
 * ROM: 0x800232A4 (268 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
#include "native/types.h"
#include "native/nat.h"
u32 pp_synth_volume_curve(u32 volume, u16 curve);

u8 pp_synth_mcmd_scale_volume(VoiceState *state, MacroCommand *command);

u8 pp_synth_mcmd_scale_volume(VoiceState *state, MacroCommand *command)
{
    {
        u16 curve;
        if ((u8)(command->word1 >> 8) == 0)
            {
                (state->volume30 = ((u8)(command->word0 >> 8) * state->volume30) >> 7);
            }
        else
            {
                (state->volume30 = ((u8)(command->word0 >> 8) * state->originalVolume34) >> 7);
            }
        (state->volume30 = state->volume30 + (u32)((u8)(command->word0 >> 16) << 16));
        if (state->volume30 > 8323072)
            {
                (state->volume30 = 8323072);
            }
        curve = (u16)(((u8)(command->word0 >> 24) << 8) | (u8)command->word1);
        (state->volume30 = pp_synth_volume_curve(state->volume30, curve));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_scale_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_scale_volume((VoiceState *)nat_ptr(a[0].v.i), (MacroCommand *)nat_obj_at(NAT_SID_MacroCommand, a[1].v.i));
    return r;
}
const PPPortInfo pp_info_synth_mcmd_scale_volume = { "synth_mcmd_scale_volume", 0x800232A4u, "ii", 'i', 8, pp_thunk_synth_mcmd_scale_volume, 'g' };
