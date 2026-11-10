/* gamecore/wave2/musyx/overrides/func_8002517C.c — HAND decompilation (MusyX engine residue).
 *   function : func_8002517C   ROM addr 0x8002517C   size 44
 *   why      : the only C in the matching repo is a host stream model (not a candidate);
 *              written from the disassembly (tools/port2/musyx/mdisasm.py func_8002517C).
 *   what     : wrapper: returns func_800075E0(0x800586A8, 0, 0) (v0 passed through).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
u32 pp_func_8002517C(void)
{
    return pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x800586A8u), pp_ai(0), pp_ai(0));
}

PPRet pp_thunk_func_8002517C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; r.i = pp_func_8002517C();
    return r;
}
const PPPortInfo pp_info_func_8002517C = { "func_8002517C", 0x8002517Cu, "", 'i', 32, pp_thunk_func_8002517C, 'o' };
