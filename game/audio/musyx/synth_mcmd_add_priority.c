/*
 * synth_mcmd_add_priority — SoundMacro command 0x37 (ADD_PRIORITY): adds a
 * signed 16-bit value to the voice's priority, clamped to 0..255, and
 * applies it with voiceSetPriority().
 *
 * ROM: 0x80022514 (108 bytes)
 */
#include "pp_rt.h"

u8 pp_synth_mcmd_add_priority(u32 state, u32 command);

u8 pp_synth_mcmd_add_priority(u32 state, u32 command)
{
    {
        s32 delta;
        s32 value;
        delta = (s16)(pp_ld_u32(command + 0 /*MacroCommand.word*/ + 0 * 4u) >> 16);
        value = (s16)(pp_ld_u8(state + 46 /*MacroState.field2E*/) + delta);
        if (value < 0)
            {
                value = 0;
            }
        else
            {
                value = (s16)(value > 255 ? 255 : value);
            }
        pp_call_v(0x8001EF8Cu, "ii", "voiceSetPriority", 2, pp_ai(state), pp_ai((u8)value));
        return 0;
    }
}

PPRet pp_thunk_synth_mcmd_add_priority(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_mcmd_add_priority(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_mcmd_add_priority = { "synth_mcmd_add_priority", 0x80022514u, "ii", 'i', 8, pp_thunk_synth_mcmd_add_priority, 'g' };
