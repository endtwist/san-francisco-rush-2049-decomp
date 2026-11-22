/*
 * struct_callback_init — blit callback that points a blit at a boot-data image.
 *
 * Stores the image record's address as the blit's image pointer, calls UpdateBlit, clears the animation
 * function and returns 1.
 *
 * ROM: 0x8010B528 (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

#define BLIT_IMAGE_STRUCT 0x80116DE0u  /* origin: the image record of the boot data the blit shows */

void pp_UpdateBlit(Blit *spr);
s32 pp_struct_callback_init(Blit *blit);

s32 pp_struct_callback_init(Blit *blit)
{
    blit->image = BLIT_IMAGE_STRUCT;
    pp_UpdateBlit(blit);
    blit->anim_func = 0;
    return 1;
}

PPRet pp_thunk_struct_callback_init(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_struct_callback_init((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_struct_callback_init = { "struct_callback_init", 0x8010B528u, "i", 'i', 32, pp_thunk_struct_callback_init, 'g' };
