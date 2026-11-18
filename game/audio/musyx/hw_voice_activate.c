/*
 * hw_voice_activate — MusyX hardware layer: starts a voice by putting its
 * envelope into the attack phase and marking it active.
 *
 * ROM: 0x80011C84 (84 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"

void pp_hw_voice_activate(u16 index);

void pp_hw_voice_activate(u16 index)
{
    {
        u32 audio = LD(g_hw.voice_slots) + index * 104u;
        hw_env_attack(audio);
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
