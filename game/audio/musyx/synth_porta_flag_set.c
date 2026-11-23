/*
 * synth_porta_flag_set — MusyX synth: stores the portamento-active byte for
 * (channel, set), in porta_active[set * 16 + channel], or in
 * synth_porta_flags[channel] when set is 255.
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
        MX_CHECK(channel, synth_porta_flags);
        synth_porta_flags[channel] = value;
    }
}
