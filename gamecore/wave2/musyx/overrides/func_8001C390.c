/* gamecore/wave2/musyx/overrides/func_8001C390.c — HAND decompilation (MusyX engine residue).
 *   function : func_8001C390   ROM addr 0x8001C390   size 60
 *   why      : the only C in the matching repo is a host-behaviour model (not a candidate);
 *              written from the disassembly (tools/port2/musyx/mdisasm.py func_8001C390).
 *   what     : clears byte 0 of every 0x18-byte record of the table at 0x8004FA50, one
 *              record per voice (count = u8 at 0x8004FA18, the voice count).
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_func_8001C390(void)
{
    u32 n = pp_ld_u8(0x8004FA18u);
    u32 p = 0x8004FA50u, end;
    if ((s32)n <= 0)
        return;
    end = p + n * 0x18u;
    do {                                  /* do-while as in the ROM (sltu after the step) */
        p += 0x18u;
        pp_st_u8(p - 0x18u, 0);
    } while (p < end);
}

PPRet pp_thunk_func_8001C390(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_func_8001C390();
    return r;
}
const PPPortInfo pp_info_func_8001C390 = { "func_8001C390", 0x8001C390u, "", 'v', 32, pp_thunk_func_8001C390, 'o' };
