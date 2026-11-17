/* game/audio/musyx/snd_pre_nmi.c — HAND decompilation (MusyX engine residue).
 *   function : snd_pre_nmi   ROM addr 0x800205E4   size 44
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py snd_pre_nmi).
 *   what     : wrapper: calls hw_ai_halt() (no arguments set up).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_snd_pre_nmi(void)
{
    pp_call_v(0x80014D1Cu, "", "hw_ai_halt", 0);
}

PPRet pp_thunk_snd_pre_nmi(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_snd_pre_nmi();
    return r;
}
const PPPortInfo pp_info_snd_pre_nmi = { "snd_pre_nmi", 0x800205E4u, "", 'v', 32, pp_thunk_snd_pre_nmi, 'o' };
