/*
 * InitBlit — fills a blit record from its texture name.
 *
 * A blit's name 0 gives an empty blit with the placeholder image BLIT_EMPTY_IMAGE, name -1 a blit with no image; any other name is
 * looked up with MBOX_FindTexture_Err and the blit takes the texture's width and height. In every case the state is cleared, alpha is
 * 255 and the top, bottom, left, right and colour crop values are -1.
 *
 * ROM: 0x800B362C (216 bytes)
 */
#include "pp_rt.h"
#include "native/nat_idx.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

#undef InitBlit /* rom_calls.h: the registry call macro of this function */

void InitBlit(Blit *blit);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* MBOX_FindTexture_Err.c */

/* the placeholder image of an empty blit: the address of the record blit_empty_image is kept as the image handle value */
#define BLIT_EMPTY_IMAGE nat_map_n64(&blit_empty_image)

/* a halfword of a texture directory entry (36 bytes inside a loaded resource, no member boundary: read through the address map) */
static u16 texdef_u16(u32 n64)
{
    return (u16)(nat_peek_u32(n64 & ~3u) >> (16 - 8 * (n64 & 2u)));
}

void InitBlit(Blit *blit)
{
    if (blit->name == 0) {
        blit->tex_index = 0;
        blit->info = NULL;
        blit->width = 0;
        blit->height = 0;
        blit->image = BLIT_EMPTY_IMAGE;
    } else if (blit->name == 0xFFFFFFFFu) {
        blit->tex_index = 0;
        blit->info = NULL;
        blit->width = 0;
        blit->height = 0;
        blit->image = 0;
    } else {
        void *entry = pp_MBOX_FindTexture_Err((const char *)nat_ptr(blit->name), (s16 *)&blit->tex_index, 0, (s8)(lang.unk_0_0 - 1), 1);
        u32 found = nat_map_n64(entry);       /* the texture directory entry (36 bytes inside a loaded resource), 0 when there is none */

        blit->info = (heap_80097798_16416 *)entry;
        blit->width = (s16)(found != 0 ? texdef_u16(found + 16) : 0);
        blit->height = (s16)(found != 0 ? texdef_u16(found + 18) : 0);
        blit->image = 0;
    }
    blit->state = 0;
    blit->alpha = 255;
    blit->top = -1;
    blit->bot = -1;
    blit->left = -1;
    blit->right = -1;
    blit->color = -1;
}

PPRet pp_thunk_InitBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    InitBlit((Blit *)nat_map_host(a[0].v.i));
    return r;
}
const PPPortInfo pp_info_InitBlit = { "InitBlit", 0x800B362Cu, "i", 'v', 32, pp_thunk_InitBlit, 'g' };
