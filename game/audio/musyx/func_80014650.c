/* gamecore/wave2/musyx/overrides/func_80014650.c — HAND decompilation (MusyX engine residue).
 *   function : func_80014650   ROM addr 0x80014650   size 44
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_80014650).
 *   what     : calls func_800075E0(0x80038368, 0, 0).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80014650(void)
{
    /* func_800075E0(0x80038368, 0, 0) — libultra osRecvMesg-style call on the audio queue */
    pp_call_v(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x80038368u), pp_ai(0), pp_ai(0));
}

PPRet pp_thunk_func_80014650(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_func_80014650();
    return r;
}
const PPPortInfo pp_info_func_80014650 = { "func_80014650", 0x80014650u, "", 'v', 32, pp_thunk_func_80014650, 'o' };
