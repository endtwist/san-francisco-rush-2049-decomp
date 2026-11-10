/* gamecore/wave2/musyx/overrides/func_80014D14.c — HAND decompilation (MusyX engine residue).
 *   function : func_80014D14   ROM addr 0x80014D14   size 8
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_80014D14).
 *   what     : empty hook (jr ra): the ROM function itself is a no-op.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80014D14(void)
{
}

PPRet pp_thunk_func_80014D14(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_func_80014D14();
    return r;
}
const PPPortInfo pp_info_func_80014D14 = { "func_80014D14", 0x80014D14u, "", 'v', 32, pp_thunk_func_80014D14, 'o' };
