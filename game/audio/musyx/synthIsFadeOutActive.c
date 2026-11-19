/*
 * synthIsFadeOutActive — MusyX: returns 1 if fader group `index` is fading
 * down (its type is not 4, it has time left and its delta is negative),
 * otherwise 0.
 *
 * ROM: 0x8001BDB8 (92 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "native/nat_bounds.h"
#include "rom_calls.h"
#include "musyx_native.h"

s32 pp_synthIsFadeOutActive(u8 index);

s32 pp_synthIsFadeOutActive(u8 index)
{
    ChannelState *channel = &NAT_AT(synth_channels, index);
    if (channel->type != 4 && channel->time != 0 && channel->delta < 0) {
        return 1;
    }
    return 0;
}

PPRet pp_thunk_synthIsFadeOutActive(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synthIsFadeOutActive((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthIsFadeOutActive = { "synthIsFadeOutActive", 0x8001BDB8u, "i", 'i', 32, pp_thunk_synthIsFadeOutActive, 'g' };
