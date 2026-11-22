/*
 * callback_init — blit callback that points a blit at a boot-data image.
 *
 * Stores the image record's address as the blit's image pointer, calls UpdateBlit on it and returns 1.
 *
 * ROM: 0x80100D30 (44 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

#define BLIT_IMAGE_BOOT 0x801146FCu    /* origin: the image record of the boot data the blit shows */

void pp_UpdateBlit(Blit *spr);
s32 pp_callback_init(Blit *blit);

s32 pp_callback_init(Blit *blit)
{
    blit->image = BLIT_IMAGE_BOOT;
    pp_UpdateBlit(blit);
    return 1;
}

PPRet pp_thunk_callback_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_callback_init((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_callback_init = { "callback_init", 0x80100D30u, "i", 'i', 32, pp_thunk_callback_init, 'g' };
