/* game/audio/musyx/hwIRQLeaveCritical.c — HAND decompilation (MusyX engine residue).
 *   function : hwIRQLeaveCritical   ROM addr 0x80014650   size 44
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py hwIRQLeaveCritical).
 *   what     : calls func_800075E0(0x80038368, 0, 0).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_hwIRQLeaveCritical(void)
{
    /* func_800075E0(0x80038368, 0, 0) — libultra osRecvMesg-style call on the audio queue */
    pp_call_v(0x800075E0u, "iii", "osSendMesg", 3, pp_ai(0x80038368u), pp_ai(0), pp_ai(0));
}

PPRet pp_thunk_hwIRQLeaveCritical(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_hwIRQLeaveCritical();
    return r;
}
const PPPortInfo pp_info_hwIRQLeaveCritical = { "hwIRQLeaveCritical", 0x80014650u, "", 'v', 32, pp_thunk_hwIRQLeaveCritical, 'o' };
