/*
 * font_size_set — selects a font under the text lock.
 *
 * Takes the font lock, calls text_font_set with sel, releases the lock and returns the previous font (nat_font_set_locked is that sequence).
 *
 * ROM: 0x800B42F0 (112 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat_locks.h"

s32 pp_font_size_set(s32 sel);

s32 pp_font_size_set(s32 sel)
{
    return nat_font_set_locked(sel);
}

PPRet pp_thunk_font_size_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_font_size_set((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_font_size_set = { "font_size_set", 0x800B42F0u, "i", 'i', 32, pp_thunk_font_size_set, 'g' };
