/*
 * blit_hide_callback — blit callback that shows a blit while the menu row word is zero.
 *
 * Hides the blit (its hide byte) when the `menurow` word is nonzero and returns 1. Otherwise it
 * points the blit's image at the boot-data image record, calls UpdateBlit and clears its animation function.
 *
 * ROM: 0x8010B560 (112 bytes)
 * Native: the blit is a Blit record; the image pointer is the colour record of the boot data (blit_color_shown); UpdateBlit is a direct call on the record.
 */
#include "native/types.h"

void pp_UpdateBlit(Blit *spr);
s8 pp_blit_hide_set(Blit *blit, s32 value);   /* input/blit_hide_set.c */
s32 pp_blit_hide_callback(Blit *blt);

s32 pp_blit_hide_callback(Blit *blt)
{
    if (pp_blit_hide_set(blt, (s32)menurow != 0))
        return 1;
    blt->image = blit_color_shown;   /* the image record of the boot data this callback shows */
    pp_UpdateBlit(blt);
    blt->anim_func = NULL;
    return 1;
}
