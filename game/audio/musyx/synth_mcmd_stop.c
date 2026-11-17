/*
 * synth_mcmd_stop — SoundMacro command 0x01 (STOP): returns to the position
 * saved by GOTO (offsets 8 and 0xC) if the command asks for it and one
 * exists; otherwise ends the voice like END and returns 1.
 *
 * Also holds local copies of the helper functions listed below.
 *
 * ROM: 0x80021BC0 (48 bytes)  synth_mcmd_end
 * ROM: 0x80021BF0 (104 bytes)  synth_mcmd_stop
 */
#include "pp_rt.h"

static u8 pp_synth_mcmd_end(u32 state, u32 command);
u8 pp_synth_mcmd_stop(u32 state, u32 command);

static u8 pp_synth_mcmd_end(u32 state, u32 command)
{
    {
        pp_call_v(0x8001EB10u, "i", "vidRemoveVoiceReferences", 1, pp_ai(state));
        pp_call_v(0x8001F6ECu, "i", "voiceFree", 1, pp_ai(state));
        return 1;
    }
}

u8 pp_synth_mcmd_stop(u32 state, u32 command)
{
    {
        if (((pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 8) & 255) == 0 || pp_ld_u32(state + 8 /*MacroState_80021BF0.field08*/) == 0)
            {
                return pp_synth_mcmd_end(state, command);
            }
        pp_st_u32(state + 0 /*MacroState_80021BF0.field00*/, pp_ld_u32(state + 8 /*MacroState_80021BF0.field08*/));
        pp_st_u32(state + 4 /*MacroState_80021BF0.field04*/, pp_ld_u32(state + 12 /*MacroState_80021BF0.field0C*/));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_stop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_stop(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_stop = { "synth_mcmd_stop", 0x80021BF0u, "ii", 'i', 8, pp_thunk_synth_mcmd_stop, 'g' };
