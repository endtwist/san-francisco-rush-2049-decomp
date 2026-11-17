/*
 * hwInit — MusyX hardware layer: starts the audio hardware side.
 *
 * Clears the AI pause flag (0x80038291), creates the engine lock
 * (hw_lock_init), records flag bit 0x100000 of `flags` in 0x80038290 (it
 * picks 24 instead of 16 AI buffers in hw_ai_thread and the DMA list sizing
 * in hw_dma_init), starts the AI driver for `frequency` (hw_ai_init rewrites
 * it to the rate the hardware actually runs at) and then runs
 * hw_init_common() with the mode derived from `flags`. Always returns 0.
 *
 * ROM: 0x800143C0 (116 bytes)
 */
#include "pp_rt.h"

s32 pp_hwInit(u32 frequency, u16 count, u16 size, u32 flags);

s32 pp_hwInit(u32 frequency, u16 count, u16 size, u32 flags)
{
    {
        pp_st_u8(0x80038291u, 0);
        pp_call_v(0x80014550u, "", "hw_lock_init", 0);
        pp_st_u8(0x80038290u, (u8)((flags & 1048576) != 0));
        pp_call_v(0x80010C68u, "i", "hw_ai_init", 1, pp_ai(frequency));
        pp_call_v(0x80014198u, "iiii", "hw_init_common", 4, pp_ai(frequency), pp_ai(count), pp_ai(size), pp_ai((u8)pp_call_i(0x80014374u, "i", "hw_flags_to_mode", 1, pp_ai(flags))));
        return 0;
    }
}

PPRet pp_thunk_hwInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hwInit(a[0].v.i, (u16)a[1].v.i, (u16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hwInit = { "hwInit", 0x800143C0u, "iiii", 'i', 32, pp_thunk_hwInit, 'g' };
