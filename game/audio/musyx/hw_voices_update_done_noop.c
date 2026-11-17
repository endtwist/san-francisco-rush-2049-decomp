/* game/audio/musyx/hw_voices_update_done_noop.c — HAND decompilation (MusyX engine residue).
 *   function : hw_voices_update_done_noop   ROM addr 0x80014D14   size 8
 *   why      : no C candidate in the matching repo; written from the disassembly
 *              (tools/port2/musyx/mdisasm.py hw_voices_update_done_noop).
 *   what     : empty hook (jr ra): the ROM function itself is a no-op.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_hw_voices_update_done_noop(void)
{
}

PPRet pp_thunk_hw_voices_update_done_noop(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    (void)a; pp_hw_voices_update_done_noop();
    return r;
}
const PPPortInfo pp_info_hw_voices_update_done_noop = { "hw_voices_update_done_noop", 0x80014D14u, "", 'v', 32, pp_thunk_hw_voices_update_done_noop, 'o' };
