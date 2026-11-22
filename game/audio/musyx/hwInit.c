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
#include "native/types.h"
#include "native/nat.h"
void pp_hw_lock_init(void);
void pp_hw_ai_init(u32 *frequency);
void pp_hw_init_common(const u32 *frequency, u16 count, u16 size, u8 mode);
u8 pp_hw_flags_to_mode(u32 flags);

s32 pp_hwInit(u32 *frequency, u16 count, u16 size, u32 flags);

/* `frequency` is the word the caller keeps the rate in: hw_ai_init rewrites it to the rate the AI really runs at */
s32 pp_hwInit(u32 *frequency, u16 count, u16 size, u32 flags)
{
    hw.ai_paused = 0;
    pp_hw_lock_init();
    hw.ai_ring_24 = (u8)((flags & 1048576) != 0);
    pp_hw_ai_init(frequency);
    pp_hw_init_common(frequency, count, size, pp_hw_flags_to_mode(flags));
    return 0;
}

PPRet pp_thunk_hwInit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_hwInit((u32 *)nat_ptr(a[0].v.i), (u16)a[1].v.i, (u16)a[2].v.i, a[3].v.i);
    return r;
}
const PPPortInfo pp_info_hwInit = { "hwInit", 0x800143C0u, "iiii", 'i', 32, pp_thunk_hwInit, 'g' };
