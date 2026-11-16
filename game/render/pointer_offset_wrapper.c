/* OVERRIDE of pointer_offset_wrapper (ROM 0x8008AD48, 36 bytes, subsystem game_loop) — hand-maintained.
 *   forked from: gen/game_loop/pointer_offset_wrapper.c
 *   generated-hash: c70fc36268ea
 *   reason: returns the strcmp v0: ROM 0x8008AD48 is a0+=4, a1+=4, jal 0x8008AD04 (strcmp) / lw ra / jr ra with nothing touching v0; it is the comparator of bsearch 0x80092C58 for the 20-byte venue records (0x800BB9B0, name at +4), whose ROM code branches on v0 after the jalr. The decomp types it void, so the generated port returned 0 = equal (docs/075 race_load_cmp_name4 works around it). Harvest misc (docs/080 sec. 6).
 * Replaces the generated body in the build and the registry (docs/058).
 * Keep the pp_pointer_offset_wrapper signature, pp_thunk_pointer_offset_wrapper and pp_info_pointer_offset_wrapper (origin 'o'). */
#include "pp_rt.h"

s32 pp_pointer_offset_wrapper(s32 arg0, s32 arg1);

/* pointer_offset_wrapper @ 0x8008AD48: mechanically ported by port.py */
s32 pp_pointer_offset_wrapper(s32 arg0, s32 arg1)
{
    {
        return ((s32)pp_call_i(0x8008AD04u, "ii", "func_8008AD04", 2, pp_ai((u32)(((u32)((arg0 + 4))))), pp_ai((u32)(((u32)((arg1 + 4)))))));
    }
}

PPRet pp_thunk_pointer_offset_wrapper(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_pointer_offset_wrapper((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_pointer_offset_wrapper = { "pointer_offset_wrapper", 0x8008AD48u, "ii", 'i', 32, pp_thunk_pointer_offset_wrapper, 'o' };
