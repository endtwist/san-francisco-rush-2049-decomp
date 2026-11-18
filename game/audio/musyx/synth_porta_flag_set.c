/*
 * synth_porta_flag_set — MusyX synth: stores the portamento-active byte for
 * (channel, set), at 0x800560C0 + set * 16 + channel, or at 0x80056140 +
 * channel when set is 255.
 *
 * ROM: 0x80020FDC (76 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "musyx_native.h"

void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value);

/* Set 255 is the table of the 32 external voices; the other sets are 16 channels each. */
void pp_synth_porta_flag_set(u8 channel, u8 set, u8 value)
{
    if (set != 255) {
        MX_CHECK(set * 16 + channel, porta_active);
        porta_active[set * 16 + channel] = value;
    } else {
        MX_CHECK(channel, arr_80056140);
        arr_80056140[channel] = value;
    }
}

PPRet pp_thunk_synth_porta_flag_set(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_synth_porta_flag_set((u8)a[0].v.i, (u8)a[1].v.i, (u8)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_synth_porta_flag_set = { "synth_porta_flag_set", 0x80020FDCu, "iii", 'v', 32, pp_thunk_synth_porta_flag_set, 'g' };
