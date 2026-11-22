/*
 * snd_pre_nmi — MusyX: reset (pre-NMI) hook. Calls pp_hw_ai_halt() so the AI
 * thread stops reacting to events.
 *
 * ROM: 0x800205E4 (44 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"
void pp_hw_ai_halt(void);

void pp_snd_pre_nmi(void)
{
    pp_hw_ai_halt();
}

PPRet pp_thunk_snd_pre_nmi(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_snd_pre_nmi();
    return r;
}
const PPPortInfo pp_info_snd_pre_nmi = { "snd_pre_nmi", 0x800205E4u, "", 'v', 32, pp_thunk_snd_pre_nmi, 'o' };
