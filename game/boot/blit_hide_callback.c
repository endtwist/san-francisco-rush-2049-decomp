/*
 * blit_hide_callback — blit callback that shows a blit while 0x80149D98 is zero.
 *
 * Hides the blit (byte +26) when the word at 0x80149D98 is nonzero and returns 1. Otherwise it
 * points the blit's image at 0x80117358, calls UpdateBlit and clears its animation function
 * (+0x28). The file holds a private helper that sets the hide byte and calls UpdateBlit when
 * it changes.
 *
 * ROM: 0x8010B560 (112 bytes)
 * Native: the blit is a Blit record; 0x80149D98 is the model's `menurow` word. The image word is the N64 address of the
 * image data (the model keeps it as u32); UpdateBlit stays a ROM-address call and takes the record's N64 address.
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"

static s32 Hidden(Blit *blt, s32 hide);
s32 pp_blit_hide_callback(Blit *blt);

static /* Hidden @ 0x00000000 */
s32 Hidden(Blit *blt, s32 hide)
{
    if (hide != blt->hide) {
        blt->hide = (s8)hide;
        UpdateBlit(nat_map_n64(blt));
    }
    return blt->hide;
}

/* blit_hide_callback @ 0x8010B560 */
s32 pp_blit_hide_callback(Blit *blt)
{
    if (Hidden(blt, (s32)menurow != 0))
        return 1;
    blt->image = 0x80117358u;
    UpdateBlit(nat_map_n64(blt));
    blt->anim_func = 0;
    return 1;
}

PPRet pp_thunk_blit_hide_callback(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_blit_hide_callback((Blit *)nat_ptr(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_blit_hide_callback = { "blit_hide_callback", 0x8010B560u, "i", 'i', 32, pp_thunk_blit_hide_callback, 'g' };
