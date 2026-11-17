/*
 * callback_init — blit callback that points a blit at the image at 0x801146FC.
 *
 * Stores 0x801146FC as the blit's image pointer (+4), calls UpdateBlit on it and returns 1.
 *
 * ROM: 0x80100D30 (44 bytes)
 */
#include "pp_rt.h"

s32 pp_callback_init(u32 arg0);

/* callback_init @ 0x80100D30 */
s32 pp_callback_init(u32 arg0)
{
    {
        pp_st_u32(arg0 + 4 * 1u, 0x801146FCu);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
        return 1;
    }
}

PPRet pp_thunk_callback_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_callback_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_callback_init = { "callback_init", 0x80100D30u, "i", 'i', 32, pp_thunk_callback_init, 'g' };
