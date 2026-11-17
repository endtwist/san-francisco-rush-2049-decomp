/*
 * hw_reinit — MusyX hardware layer: hwInit() without starting the AI thread.
 *
 * Creates the engine lock, changes the DAC rate with hw_ai_set_frequency()
 * and runs hw_init_common(). Always returns 0. Used when the engine is
 * restarted at another rate.
 *
 * ROM: 0x80014434 (84 bytes)
 */
#include "pp_rt.h"

s32 pp_hw_reinit(u32 frequency, u16 count, u16 size, u32 flags);

s32 pp_hw_reinit(u32 frequency, u16 count, u16 size, u32 flags)
{
    {
        pp_call_v(0x80014550u, "", "hw_lock_init", 0);
        pp_call_v(0x80010D3Cu, "i", "hw_ai_set_frequency", 1, pp_ai(frequency));
        pp_call_v(0x80014198u, "iiii", "hw_init_common", 4, pp_ai(frequency), pp_ai(count), pp_ai(size), pp_ai((u8)pp_call_i(0x80014374u, "i", "hw_flags_to_mode", 1, pp_ai(flags))));
        return 0;
    }
}

PPRet pp_thunk_hw_reinit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hw_reinit(a[0].v.i, (u16)a[1].v.i, (u16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hw_reinit = { "hw_reinit", 0x80014434u, "iiii", 'i', 32, pp_thunk_hw_reinit, 'g' };
