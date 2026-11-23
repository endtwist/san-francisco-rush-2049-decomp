/*
 * callback_init — blit callback that points a blit at a boot-data image.
 *
 * Stores the image record as the blit's image pointer, calls UpdateBlit on it and returns 1.
 *
 * ROM: 0x80100D30 (44 bytes)
 */
#include "native/types.h"

void pp_UpdateBlit(Blit *spr);
s32 pp_callback_init(Blit *blit);

s32 pp_callback_init(Blit *blit)
{
    blit->image = frame_loop_state.blit_color;   /* the image record of the boot data the blit shows */
    pp_UpdateBlit(blit);
    return 1;
}
