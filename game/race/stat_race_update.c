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
 * dc-direct: 0x800EF5B0=game/hud/RenameBlit.c
 */
#include "pp_rt.h"
#include "native/types.h"
#include "native/nat.h"
#include "rom_calls.h"
void pp_UpdateBlit(Blit *spr);
void pp_RenameBlit(Blit *blit, u32 name, s32 preserve);   /* hud/RenameBlit.c */

#undef stat_race_update /* rom_calls.h: the registry call macro of this function */

void stat_race_update(Blit *blt, s32 index, s32 hSize, s32 vSize);

void stat_race_update(Blit *blt, s32 index, s32 hSize, s32 vSize)
{
    s32 row;
    s32 col;
    s32 secPerRow;

    if (blt == NULL)
        return;
    if (blt->info == NULL || blt->info->width == 0) {
        pp_RenameBlit(blt, blt->name, 1);
        if (blt->info == NULL)
            return;
    }
    secPerRow = pp_div_s32(blt->info->width, hSize);
    if (secPerRow == 0)
        secPerRow = 1;
    row = pp_div_s32(index, secPerRow);
    col = pp_rem_s32(index, secPerRow);
    blt->top = (s16)(row * vSize);
    blt->bot = (s16)(blt->top + vSize - 1);
    if (blt->flip != 0) {
        col = secPerRow - col - 1;
        blt->left = (s16)(pp_rem_s32(blt->info->width, hSize) + col * hSize);
        blt->right = (s16)(blt->left + hSize - 1);
    } else {
        blt->left = (s16)(col * hSize);
        blt->right = (s16)(blt->left + hSize - 1);
    }
    pp_UpdateBlit(blt);
}

PPRet pp_thunk_stat_race_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    {
        Blit *blt = a[0].v.i ? (Blit *)nat_ptr(a[0].v.i) : NULL;
        u32 info = blt ? nat_peek_u32(a[0].v.i + 8) : 0;     /* the texture record is a heap object: made from the image (the pointer word of the import is a token until then) */

        if (info != 0)
            blt->info = (heap_80097798_16416 *)nat_obj_at(NAT_SID_heap_80097798_16416, info);
        stat_race_update(blt, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    }
    return r;
}
const PPPortInfo pp_info_stat_race_update = { "stat_race_update", 0x800FE5B0u, "iiii", 'v', 32, pp_thunk_stat_race_update, 'g' };
