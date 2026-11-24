/*
 * stat_race_update — sizes one stats-screen image.
 *
 * Sets the top, bottom, left and right edges of the blit from vSize and hSize,
 * then calls UpdateBlit. A null blit is ignored. When the blit has no texture
 * record (or one of width 0) it is renamed with its own name first (RenameBlit
 * looks the texture up again) and ignored if it still has none.
 *
 * ROM: 0x800FE5B0 (396 bytes)
 *
 */
#include "native/types.h"
#include "native/loaders/nl_objs.h"
void pp_UpdateBlit(Blit *spr);
void pp_RenameBlit(Blit *blit, const u8 *name, s32 preserve);   /* hud/RenameBlit.c */

void stat_race_update(Blit *blt, s32 index, s32 hSize, s32 vSize);

/* The width of the blit's texture: the blit's info is the texture directory entry that InitBlit and RenameBlit stored (an NlTexture of the loader). */
static s32 texture_width(const Blit *blt)
{
    return ((const NlTexture *)blt->info)->width;
}

void stat_race_update(Blit *blt, s32 index, s32 hSize, s32 vSize)
{
    s32 row;
    s32 col;
    s32 secPerRow;

    if (blt == NULL)
        return;
    if (blt->info == NULL || texture_width(blt) == 0) {
        pp_RenameBlit(blt, blt->name, 1);
        if (blt->info == NULL)
            return;
    }
    secPerRow = pp_div_s32(texture_width(blt), hSize);
    if (secPerRow == 0)
        secPerRow = 1;
    row = pp_div_s32(index, secPerRow);
    col = pp_rem_s32(index, secPerRow);
    blt->top = (s16)(row * vSize);
    blt->bot = (s16)(blt->top + vSize - 1);
    if (blt->flip != 0) {
        col = secPerRow - col - 1;
        blt->left = (s16)(pp_rem_s32(texture_width(blt), hSize) + col * hSize);
        blt->right = (s16)(blt->left + hSize - 1);
    } else {
        blt->left = (s16)(col * hSize);
        blt->right = (s16)(blt->left + hSize - 1);
    }
    pp_UpdateBlit(blt);
}
