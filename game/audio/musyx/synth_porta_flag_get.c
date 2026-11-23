/*
 * synth_porta_flag_get — MusyX synth: returns the portamento-active byte for
 * (channel, set), from porta_active[set * 16 + channel], or from
 * synth_porta_flags[channel] when set is 255.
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
    MX_CHECK(channel, synth_porta_flags);
    return synth_porta_flags[channel];
}
