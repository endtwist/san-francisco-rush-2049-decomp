/*
 * synth_porta_flag_get — MusyX synth: returns the portamento-active byte for
 * (channel, set), from 0x800560C0 + set * 16 + channel, or from 0x80056140 +
 * channel when set is 255.
 *
 * ROM: 0x80021028 (68 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

u8 pp_synth_porta_flag_get(u8 channel, u8 set);

/* Set 255 is the table of the 32 external voices; the other sets are 16 channels each. */
u8 pp_synth_porta_flag_get(u8 channel, u8 set)
{
    if (set != 255) {
        MX_CHECK(set * 16 + channel, porta_active);
        return porta_active[set * 16 + channel];
    }
    MX_CHECK(channel, arr_80056140);
    return arr_80056140[channel];
}

PPRet pp_thunk_synth_porta_flag_get(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = pp_synth_porta_flag_get((u8)a[0].v.i, (u8)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_synth_porta_flag_get = { "synth_porta_flag_get", 0x80021028u, "ii", 'i', 8, pp_thunk_synth_porta_flag_get, 'g' };
