/*
 * RenameBlit — changes the texture name of a blit.
 *
 * Stores the new name, then either keeps the blit's settings and only looks up the texture again (preserve nonzero) or re-initialises
 * the blit with InitBlit; finally runs UpdateBlit.
 *
 * ROM: 0x800EF5B0 (124 bytes)
 */
#include "native/types.h"
#include "hud/blit_native.h"

void pp_RenameBlit(Blit *blit, const u8 *name, s32 preserve);
void *pp_MBOX_FindTexture_Err(const char *name, s16 *out, s8 lo, s8 hi, s32 err);   /* MBOX_FindTexture_Err.c */

void pp_RenameBlit(Blit *blit, const u8 *name, s32 preserve)
{
    blit->name = (u8 *)name;
    if (preserve) {
        /* the texture lookup also fills the blit's texture index (+12) through the address it is given */
        void *entry = pp_MBOX_FindTexture_Err((const char *)blit->name, (s16 *)&blit->tex_index, 0, (s8)(lang.language - 1), 1);

        blit->info = (BlitTexture *)entry;      /* the directory entry */
    } else {
        InitBlit(blit);
    }
    pp_UpdateBlit(blit);
}
