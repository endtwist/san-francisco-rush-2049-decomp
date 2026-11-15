/* gamecore/wave2/musyx/overrides/func_8001E0D4.c — HAND decompilation (MusyX engine residue).
 *   function : func_8001E0D4   ROM addr 0x8001E0D4   size 12
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_8001E0D4).
 *   what     : empty hook (jr ra; nop padding): the ROM function itself is a no-op.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_8001E0D4(void)
{
}

PPRet pp_thunk_func_8001E0D4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_func_8001E0D4();
    return r;
}
const PPPortInfo pp_info_func_8001E0D4 = { "func_8001E0D4", 0x8001E0D4u, "", 'v', 32, pp_thunk_func_8001E0D4, 'o' };
