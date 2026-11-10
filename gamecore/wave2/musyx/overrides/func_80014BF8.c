/* gamecore/wave2/musyx/overrides/func_80014BF8.c — HAND decompilation (MusyX engine residue).
 *   function : func_80014BF8   ROM addr 0x80014BF8   size 32
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_80014BF8).
 *   what     : wrapper: calls func_80011074() (no arguments set up).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80014BF8(void)
{
    pp_call_v(0x80011074u, "", "func_80011074", 0);
}

PPRet pp_thunk_func_80014BF8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_func_80014BF8();
    return r;
}
const PPPortInfo pp_info_func_80014BF8 = { "func_80014BF8", 0x80014BF8u, "", 'v', 32, pp_thunk_func_80014BF8, 'o' };
