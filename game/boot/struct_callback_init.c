/*
 * struct_callback_init — blit callback that points a blit at a boot-data image.
 *
 * Stores the image record as the blit's image pointer, calls UpdateBlit, clears the animation
 * function and returns 1.
 *
 * ROM: 0x8010B528 (56 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_UpdateBlit(Blit *spr);
s32 pp_struct_callback_init(Blit *blit);

s32 pp_struct_callback_init(Blit *blit)
{
    blit->image = blit_color_struct;   /* the image record of the boot data the blit shows */
    pp_UpdateBlit(blit);
    blit->anim_func = NULL;
    return 1;
}
