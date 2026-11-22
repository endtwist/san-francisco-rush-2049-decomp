/*
 * RenameBlit — changes the texture name of a blit.
 *
 * Stores the new name, then either keeps the blit's settings and only looks up the texture again (preserve nonzero) or re-initialises
 * the blit with InitBlit; finally runs UpdateBlit.
 *
 * ROM: 0x800EF5B0 (124 bytes)
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
#include "hud/blit_native.h"

void pp_RenameBlit(Blit *blit, u32 name, s32 preserve);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* MBOX_FindTexture_Err.c */

void pp_RenameBlit(Blit *blit, u32 name, s32 preserve)
{
    blit->name = name;
    if (preserve) {
        /* the texture lookup also fills the blit's texture index (+12) through the address it is given */
        void *entry = pp_MBOX_FindTexture_Err((const char *)nat_ptr(blit->name), (s16 *)&blit->tex_index, 0, (s8)(lang.unk_0_0 - 1), 1);

        blit->info = (heap_80097798_16416 *)nat_ptr(nat_map_n64(entry));      /* the directory entry as a texture record object */
    } else {
        InitBlit(blit);
    }
    pp_UpdateBlit(blit);
}

PPRet pp_thunk_RenameBlit(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_RenameBlit((Blit *)nat_ptr(a[0].v.i), a[1].v.i, (s32)a[2].v.i);
    return r;
}
const PPPortInfo pp_info_RenameBlit = { "RenameBlit", 0x800EF5B0u, "iii", 'v', 32, pp_thunk_RenameBlit, 'g' };
