/*
 * state_update_global — blit callback that shows a blit while 0x80149D98 is zero.
 *
 * Hides the blit (byte +26) when the word at 0x80149D98 is nonzero and returns 1. Otherwise it
 * points the blit's image at 0x80117358, calls UpdateBlit and clears its animation function
 * (+0x28). The file holds a private helper that sets the hide byte and calls UpdateBlit when
 * it changes.
 *
 * ROM: 0x8010B560 (112 bytes)
 */
#include "pp_rt.h"

static s32 pp_Hidden(u32 blt, s32 hide);
s32 pp_state_update_global(u32 blt);

static /* Hidden @ 0x00000000 */
s32 pp_Hidden(u32 blt, s32 hide)
{
    {
        if (hide != pp_ld_s8(blt + 26 /*Blit.Hide*/))
            {
                pp_st_s8(blt + 26 /*Blit.Hide*/, (s8)hide);
                pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
            }
        return pp_ld_s8(blt + 26 /*Blit.Hide*/);
    }
}

/* state_update_global @ 0x8010B560 */
s32 pp_state_update_global(u32 blt)
{
    {
        if (pp_Hidden(blt, pp_ld_s32(0x80149D98u) != 0))
            return 1;
        pp_st_u32(blt + 4 /*Blit.image*/, 0x80117358u);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(blt));
        pp_st_u32(blt + 40 /*Blit.AnimFunc*/, 0);
        return 1;
    }
}

PPRet pp_thunk_state_update_global(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_state_update_global(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_state_update_global = { "state_update_global", 0x8010B560u, "i", 'i', 32, pp_thunk_state_update_global, 'g' };
