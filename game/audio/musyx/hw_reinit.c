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
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_hw_ai_set_frequency(u32 *frequency);
void pp_hw_lock_init(void);
u8 pp_hw_flags_to_mode(u32 flags);
void pp_hw_init_common(const u32 *frequency, u16 count, u16 size, u8 mode);

s32 pp_hw_reinit(u32 *frequency, u16 count, u16 size, u32 flags);

/* Restarts the audio hardware layer: the lock, the AI rate (the slot behind `frequency` is the request and receives the rate the AI runs
 * at, which hw_init_common also reads) and the common part of the init with the mode the flags select. */
s32 pp_hw_reinit(u32 *frequency, u16 count, u16 size, u32 flags)
{
    pp_hw_lock_init();
    pp_hw_ai_set_frequency(frequency);
    pp_hw_init_common(frequency, count, size, (u8)pp_hw_flags_to_mode(flags));
    return 0;
}

PPRet pp_thunk_hw_reinit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hw_reinit((u32 *)nat_ptr(a[0].v.i), (u16)a[1].v.i, (u16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hw_reinit = { "hw_reinit", 0x80014434u, "iiii", 'i', 32, pp_thunk_hw_reinit, 'g' };
