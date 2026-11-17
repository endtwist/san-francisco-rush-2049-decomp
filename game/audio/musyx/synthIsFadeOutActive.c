/*
 * synthIsFadeOutActive — MusyX: returns 1 if fader group `index` is fading
 * down (its type is not 4, it has time left and its delta is negative),
 * otherwise 0.
 *
 * ROM: 0x8001BDB8 (92 bytes)
 */
#include "pp_rt.h"

s32 pp_synthIsFadeOutActive(u8 index);

s32 pp_synthIsFadeOutActive(u8 index)
{
    {
        u32 state;
        state = 0x8004F300u + index * 40u;
        if (pp_ld_u8(state + 20 /*ChannelState.kind14*/) != 4 && pp_ld_u32(state + 12 /*ChannelState.pending0C*/) != 0 && pp_ld_s32(state + 8 /*ChannelState.flags08*/) < 0)
            return 1;
        return 0;
    }
}

PPRet pp_thunk_synthIsFadeOutActive(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_synthIsFadeOutActive((u8)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_synthIsFadeOutActive = { "synthIsFadeOutActive", 0x8001BDB8u, "i", 'i', 32, pp_thunk_synthIsFadeOutActive, 'g' };
