/*
 * snd_pre_nmi — MusyX: reset (pre-NMI) hook. Calls pp_hw_ai_halt() so the AI
 * thread stops reacting to events.
 *
 * ROM: 0x800205E4 (44 bytes)
 */
#include "pp_rt.h"
void pp_hw_ai_halt(void);

void pp_snd_pre_nmi(void)
{
    pp_hw_ai_halt();
}
