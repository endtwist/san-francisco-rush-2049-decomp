/* gamecore/wave2/musyx/overrides/func_800205E4.c — HAND decompilation (MusyX engine residue).
 *   function : func_800205E4   ROM addr 0x800205E4   size 44
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_800205E4).
 *   what     : wrapper: calls func_80014D1C() (no arguments set up).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_800205E4(void)
{
    pp_call_v(0x80014D1Cu, "", "func_80014D1C", 0);
}

PPRet pp_thunk_func_800205E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_func_800205E4();
    return r;
}
const PPPortInfo pp_info_func_800205E4 = { "func_800205E4", 0x800205E4u, "", 'v', 32, pp_thunk_func_800205E4, 'o' };
