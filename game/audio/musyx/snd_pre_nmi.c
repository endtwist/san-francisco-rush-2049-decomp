/*
 * snd_pre_nmi — MusyX: reset (pre-NMI) hook. Calls hw_ai_halt() so the AI
 * thread stops reacting to events.
 *
 * ROM: 0x800205E4 (44 bytes)
 */
#include "musyx.h"

void snd_pre_nmi(void)
{
    hw_ai_halt();
}
