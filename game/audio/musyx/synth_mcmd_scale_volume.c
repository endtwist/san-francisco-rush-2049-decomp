/*
 * synth_mcmd_scale_volume — SoundMacro command 0x0D (SCALEVOLUME): sets the
 * voice volume to scale * (current volume, or the original volume if the
 * command says so) / 128 plus an offset, limited to 0x7F0000 and passed
 * through the volume curve named in the command (synth_volume_curve()).
 *
 * ROM: 0x800232A4 (268 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_scale_volume(u32 state, u32 command);

u8 pp_synth_mcmd_scale_volume(u32 state, u32 command)
{
    {
        u16 curve;
        if ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u) >> 8) == 0)
            {
                pp_st_u32(state + 48 /*MacroState.volume30*/, ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) * pp_ld_u32(state + 48 /*MacroState.volume30*/)) >> 7);
            }
        else
            {
                pp_st_u32(state + 48 /*MacroState.volume30*/, ((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) * pp_ld_u32(state + 52 /*MacroState.originalVolume34*/)) >> 7);
            }
        pp_st_u32(state + 48 /*MacroState.volume30*/, pp_ld_u32(state + 48 /*MacroState.volume30*/) + (u32)((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16) << 16));
        if (pp_ld_u32(state + 48 /*MacroState.volume30*/) > 8323072)
            {
                pp_st_u32(state + 48 /*MacroState.volume30*/, 8323072);
            }
        curve = (u16)(((u8)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 24) << 8) | (u8)pp_ld_u32(command + 0 /*MacroCommand.word*/ + 1 * 4u));
        pp_st_u32(state + 48 /*MacroState.volume30*/, pp_call_i(0x8002321Cu, "ii", "synth_volume_curve", 2, pp_ai(pp_ld_u32(state + 48 /*MacroState.volume30*/)), pp_ai(curve)));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_scale_volume(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_scale_volume(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_scale_volume = { "synth_mcmd_scale_volume", 0x800232A4u, "ii", 'i', 8, pp_thunk_synth_mcmd_scale_volume, 'g' };
