/* game/audio/musyx/s3dExit.c — HAND decompilation (MusyX engine residue).
 *   function : s3dExit   ROM addr 0x8001E0D4   size 12
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py s3dExit).
 *   what     : empty hook (jr ra; nop padding): the ROM function itself is a no-op.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_s3dExit(void)
{
}

PPRet pp_thunk_s3dExit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_s3dExit();
    return r;
}
const PPPortInfo pp_info_s3dExit = { "s3dExit", 0x8001E0D4u, "", 'v', 32, pp_thunk_s3dExit, 'o' };
