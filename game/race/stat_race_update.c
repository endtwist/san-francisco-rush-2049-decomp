/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : stat_race_update
 *   ROM addr : 0x800FE5B0   size: 396 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/stat_race_update.c (byte-matched; lock src/blob/stat_race_update.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/stat_race_update.c (see docs/058). */
#include "pp_rt.h"

void pp_stat_race_update(u32 blt, s32 index, s32 hSize, s32 vSize);

/* stat_race_update @ 0x800FE5B0: mechanically ported by port.py */
void pp_stat_race_update(u32 blt, s32 index, s32 hSize, s32 vSize)
{
    {
        s32 row;
        s32 col;
        s32 secPerRow;
        if ((!blt))
            return;
        if (((!pp_ld_u32((blt + 8 /*Blit.Info*/))) || (!pp_ld_u16((pp_ld_u32((blt + 8 /*Blit.Info*/)) + 16 /*TexDef.Width*/)))))
            {
                pp_call_v(0x800EF5B0u, "iii", "func_800EF5B0", 3, pp_ai((u32)(blt)), pp_ai((u32)(pp_ld_u32((blt + 0 /*Blit.Name*/)))), pp_ai((u32)(1)));
                if ((!pp_ld_u32((blt + 8 /*Blit.Info*/))))
                    return;
            }
        (secPerRow = (s32)(pp_div_s32(((s32)(pp_ld_u16((pp_ld_u32((blt + 8 /*Blit.Info*/)) + 16 /*TexDef.Width*/)))), hSize)));
        if ((!secPerRow))
            (secPerRow = (s32)(1));
        (row = (s32)(pp_div_s32(index, secPerRow)));
        (col = (s32)(pp_rem_s32(index, secPerRow)));
        pp_st_s16((blt + 28 /*Blit.Top*/), ((s16)((row * vSize))));
        pp_st_s16((blt + 30 /*Blit.Bot*/), ((s16)(((((s32)(pp_ld_s16((blt + 28 /*Blit.Top*/)))) + vSize) - 1))));
        if (pp_ld_u8((blt + 25 /*Blit.Flip*/)))
            {
                (col = (s32)(((secPerRow - col) - 1)));
                pp_st_s16((blt + 32 /*Blit.Left*/), ((s16)(((pp_rem_s32(((s32)(pp_ld_u16((pp_ld_u32((blt + 8 /*Blit.Info*/)) + 16 /*TexDef.Width*/)))), hSize)) + (col * hSize)))));
                pp_st_s16((blt + 34 /*Blit.Right*/), ((s16)(((((s32)(pp_ld_s16((blt + 32 /*Blit.Left*/)))) + hSize) - 1))));
            }
        else
            {
                pp_st_s16((blt + 32 /*Blit.Left*/), ((s16)((col * hSize))));
                pp_st_s16((blt + 34 /*Blit.Right*/), ((s16)(((((s32)(pp_ld_s16((blt + 32 /*Blit.Left*/)))) + hSize) - 1))));
            }
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
    }
}

PPRet pp_thunk_stat_race_update(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stat_race_update((u32)a[0].v.i, (s32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_stat_race_update = { "stat_race_update", 0x800FE5B0u, "iiii", 'v', 32, pp_thunk_stat_race_update, 'g' };
