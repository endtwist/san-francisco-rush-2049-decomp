/*
 * blit_hide_callback — blit callback that shows a blit while the menu row word is zero.
 *
 * Hides the blit (its hide byte) when the `menurow` word is nonzero and returns 1. Otherwise it
 * points the blit's image at the boot-data image record, calls UpdateBlit and clears its animation function.
 * The file holds a private helper that sets the hide byte and calls UpdateBlit when it changes.
 *
 * ROM: 0x8010B560 (112 bytes)
 * Native: the blit is a Blit record; the image pointer is the colour record of the boot data (blit_color_shown); UpdateBlit is a direct call on the record.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"

void pp_UpdateBlit(Blit *spr);
static s32 Hidden(Blit *blt, s32 hide);
s32 pp_blit_hide_callback(Blit *blt);

static /* Hidden @ 0x00000000 */
s32 Hidden(Blit *blt, s32 hide)
{
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        pp_UpdateBlit(blt);
    }
    return blt->hide;
}

/* blit_hide_callback @ 0x8010B560 */
s32 pp_blit_hide_callback(Blit *blt)
{
    if (Hidden(blt, (s32)menurow != 0))
        return 1;
    blt->image = blit_color_shown;   /* the image record of the boot data this callback shows */
    pp_UpdateBlit(blt);
    blt->anim_func = NULL;
    return 1;
}

PPRet pp_thunk_blit_hide_callback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_blit_hide_callback((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_blit_hide_callback = { "blit_hide_callback", 0x8010B560u, "i", 'i', 32, pp_thunk_blit_hide_callback, 'g' };
