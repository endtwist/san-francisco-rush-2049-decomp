/*
 * hw_subframe_process — MusyX hardware layer: produces one subframe for AI
 * buffer `index`.
 *
 * When the engine is running (0x8002C630), counts down the subframes per
 * tick (0x800382A0, reloaded from 0x800382A4); on reaching 0 it runs the
 * sequencer (seqHandle) and the synth (synth_update). It then builds the
 * subframe into that AI buffer with hw_subframe_build(). Always returns 1.
 *
 * ROM: 0x80013D70 (124 bytes)
 */
#include "pp_rt.h"

s32 pp_hw_subframe_process(u16 index, u16 count);

s32 pp_hw_subframe_process(u16 index, u16 count)
{
    {
        if (pp_ld_u8(0x8002C630u) != 0)
            {
                if (({ u32 _t1 = 0x800382A0u; u32 _o = pp_ld_u32(_t1); u32 _n = _o - 1; pp_st_u32(_t1, _n); _n; }) == 0)
                    {
                        pp_st_u32(0x800382A0u, pp_ld_u32(0x800382A4u));
                        pp_call_v(0x800198C8u, "", "seqHandle", 0);
                        pp_call_v(0x8001B154u, "", "synth_update", 0);
                    }
            }
        pp_call_v(0x800139D4u, "ii", "hw_subframe_build", 2, pp_ai(pp_ld_u32(0x80038228u + index * 4u)), pp_ai(count));
        return 1;
    }
}

PPRet pp_thunk_hw_subframe_process(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hw_subframe_process((u16)a[0].v.i, (u16)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_hw_subframe_process = { "hw_subframe_process", 0x80013D70u, "ii", 'i', 32, pp_thunk_hw_subframe_process, 'g' };
