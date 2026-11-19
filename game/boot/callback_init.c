/*
 * callback_init — blit callback that points a blit at the image at 0x801146FC.
 *
 * Stores 0x801146FC as the blit's image pointer (+4), calls UpdateBlit on it and returns 1.
 *
 * ROM: 0x80100D30 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

s32 pp_callback_init(Blit *blit);

s32 pp_callback_init(Blit *blit)
{
    blit->image = 0x801146FCu;
    UpdateBlit(nat_map_n64(blit));
    return 1;
}

PPRet pp_thunk_callback_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_callback_init((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_callback_init = { "callback_init", 0x80100D30u, "i", 'i', 32, pp_thunk_callback_init, 'g' };
