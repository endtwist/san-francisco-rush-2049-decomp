/*
 * hw_voice_activate — MusyX hardware layer: starts a voice by putting its
 * envelope into the attack phase and marking it active.
 *
 * ROM: 0x80011C84 (84 bytes)
 */
#include "pp_rt.h"

void pp_hw_voice_activate(u16 index);

void pp_hw_voice_activate(u16 index)
{
    {
        u32 audio = pp_ld_u32(0x80038294u) + index * 104u;
        pp_call_v(0x80011A10u, "i", "hw_env_attack", 1, pp_ai(audio));
        pp_st_u8(audio + 0 /*AudioState.active*/, 1);
    }
}

PPRet pp_thunk_hw_voice_activate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_hw_voice_activate((u16)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_hw_voice_activate = { "hw_voice_activate", 0x80011C84u, "i", 'v', 32, pp_thunk_hw_voice_activate, 'g' };
