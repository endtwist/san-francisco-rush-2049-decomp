/* gamecore/wave2/musyx/overrides/func_80014CFC.c — HAND decompilation (MusyX engine residue).
 *   function : func_80014CFC   ROM addr 0x80014CFC   size 12
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_80014CFC).
 *   what     : empty hook that only spills a0/a1 to the caller frame home slots.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80014CFC(u32 a0, u32 a1)
{
    /* sw a0,0(sp); sw a1,4(sp): spills both arguments to the caller's home slots */
    pp_st_u32(pp_sp + 0, a0);
    pp_st_u32(pp_sp + 4, a1);
}

PPRet pp_thunk_func_80014CFC(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_80014CFC(a[0].v.i, a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_80014CFC = { "func_80014CFC", 0x80014CFCu, "ii", 'v', 32, pp_thunk_func_80014CFC, 'o' };
