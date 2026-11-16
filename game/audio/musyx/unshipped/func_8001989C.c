/* gamecore/wave2/musyx/overrides/func_8001989C.c — HAND decompilation (MusyX engine residue).
 *   function : func_8001989C   ROM addr 0x8001989C   size 44
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py func_8001989C).
 *   what     : predicate on the word at a0: 1 if it is -1 or has bit 31 clear, else 0.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
u32 pp_func_8001989C(u32 a0)
{
    u32 w = pp_ld_u32(a0);
    if (w == 0xFFFFFFFFu)
        return 1;
    return (w & 0x80000000u) == 0;      /* sltiu (w & 0x80000000), 1; andi 0xFF */
}

PPRet pp_thunk_func_8001989C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = pp_func_8001989C(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_8001989C = { "func_8001989C", 0x8001989Cu, "i", 'i', 32, pp_thunk_func_8001989C, 'o' };
