/*
 * struct_callback_init — blit callback that points a blit at the image at 0x80116DE0.
 *
 * Stores 0x80116DE0 as the blit's image pointer (+4), calls UpdateBlit, clears the animation
 * function (+0x28) and returns 1.
 *
 * ROM: 0x8010B528 (56 bytes)
 */
#include "pp_rt.h"

s32 pp_struct_callback_init(u32 arg0);

/* struct_callback_init @ 0x8010B528 */
s32 pp_struct_callback_init(u32 arg0)
{
    {
        pp_st_u32(arg0 + 4 * 1u, 0x80116DE0u);
        pp_call_v(0x80094EC8u, "i", "UpdateBlit", 1, pp_ai(arg0));
        pp_st_s32(arg0 + 40 * 1u, 0);
        return 1;
    }
}

PPRet pp_thunk_struct_callback_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_struct_callback_init(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_struct_callback_init = { "struct_callback_init", 0x8010B528u, "i", 'i', 32, pp_thunk_struct_callback_init, 'g' };
