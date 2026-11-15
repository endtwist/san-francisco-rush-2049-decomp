/* gamecore/wave2/musyx/overrides/func_80014BD8.c — HAND decompilation (MusyX engine residue).
 *   function : func_80014BD8   ROM addr 0x80014BD8   size 32
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_80014BD8).
 *   what     : wrapper: tail-calls func_80010E80 with its own a0 (ROM live-in of func_80010E80: a0).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_80014BD8(u32 a0)
{
    /* a0 is not touched before the jal: func_80010E80 receives this function's a0 */
    pp_call_v(0x80010E80u, "i", "func_80010E80", 1, pp_ai(a0));
}

PPRet pp_thunk_func_80014BD8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_func_80014BD8(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80014BD8 = { "func_80014BD8", 0x80014BD8u, "i", 'v', 32, pp_thunk_func_80014BD8, 'o' };
