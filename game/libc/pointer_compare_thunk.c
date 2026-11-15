/* OVERRIDE of pointer_compare_thunk (ROM 0x8009508C, 32 bytes, subsystem game_loop) — hand-maintained.
 *   forked from: gen/game_loop/pointer_compare_thunk.c
 *   generated-hash: c1b15dc1fc49
 *   reason: returns the strcmp v0: ROM 0x8009508C is jal 0x8008AD04 (strcmp) / lw ra / jr ra with nothing touching v0, and its only use is as the comparator of bsearch 0x80092C58 (passed by 0x800B24EC and sound_bank_load), whose ROM code branches on v0 right after the jalr (0x80092CDC bgez v0, 0x80092D40 bnel v0). The decomp types it void (byte-identical: void vs int is invisible in the machine code), so the generated port returned 0 = equal and bsearch returned the middle entry (the race-load bug of docs/075, worked around by the hand entry race_load_cmp_name). Harvest misc (docs/080 sec. 6).
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_pointer_compare_thunk signature, pp_thunk_pointer_compare_thunk and pp_info_pointer_compare_thunk (origin 'o'). */
#include "pp_rt.h"

s32 pp_pointer_compare_thunk(u32 arg0, u32 arg1);

/* pointer_compare_thunk @ 0x8009508C: mechanically ported by port.py */
s32 pp_pointer_compare_thunk(u32 arg0, u32 arg1)
{
    {
        return ((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(arg0)), pp_ai((u32)(arg1))));
    }
}

PPRet pp_thunk_pointer_compare_thunk(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pointer_compare_thunk((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pointer_compare_thunk = { "pointer_compare_thunk", 0x8009508Cu, "ii", 'i', 32, pp_thunk_pointer_compare_thunk, 'o' };
