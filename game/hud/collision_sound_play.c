/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : collision_sound_play
 *   ROM addr : 0x800B362C   size: 216 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/collision_sound_play.c (byte-matched; lock src/blob/collision_sound_play.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/collision_sound_play.c (see docs/058). */
#include "pp_rt.h"

void pp_collision_sound_play(u32 blit);

/* collision_sound_play @ 0x800B362C: mechanically ported by port.py */
void pp_collision_sound_play(u32 blit)
{
    {
        if ((pp_ld_u32((blit + 0 /*Blit.name*/)) == ((u32)(0))))
            {
                pp_st_s16((blit + 12 /*Blit.texIndex*/), ((s16)(0)));
                pp_st_u32((blit + 8 /*Blit.info*/), ((u32)(0)));
                pp_st_u16((blit + 20 /*Blit.width*/), ((u16)(0)));
                pp_st_u16((blit + 22 /*Blit.height*/), ((u16)(0)));
                pp_st_u32((blit + 4 /*Blit.image*/), ((u32)(0x80110664u)));
            }
        else
            if ((pp_ld_u32((blit + 0 /*Blit.name*/)) == ((u32)((-1)))))
                {
                    pp_st_s16((blit + 12 /*Blit.texIndex*/), ((s16)(0)));
                    pp_st_u32((blit + 8 /*Blit.info*/), ((u32)(0)));
                    pp_st_u16((blit + 20 /*Blit.width*/), ((u16)(0)));
                    pp_st_u16((blit + 22 /*Blit.height*/), ((u16)(0)));
                    pp_st_u32((blit + 4 /*Blit.image*/), ((u32)(0)));
                }
            else
                {
                    pp_st_u32((blit + 8 /*Blit.info*/), pp_call_i(0x800B24ECu, "iiiii", "func_800B24EC", 5, pp_ai((u32)(pp_ld_u32((blit + 0 /*Blit.name*/)))), pp_ai((u32)((blit + 12 /*Blit.texIndex*/))), pp_ai((u32)(((s8)(0)))), pp_ai((u32)(((s8)((((s32)(pp_ld_u8(0x80140BDCu))) - 1))))), pp_ai((u32)(1))));
                    pp_st_u16((blit + 20 /*Blit.width*/), pp_ld_u16((pp_ld_u32((blit + 8 /*Blit.info*/)) + 16 /*TexDef.width*/)));
                    pp_st_u16((blit + 22 /*Blit.height*/), pp_ld_u16((pp_ld_u32((blit + 8 /*Blit.info*/)) + 18 /*TexDef.height*/)));
                    pp_st_u32((blit + 4 /*Blit.image*/), ((u32)(0)));
                }
        pp_st_u16((blit + 18 /*Blit.state*/), ((u16)(0)));
        pp_st_u8((blit + 24 /*Blit.alpha*/), ((u8)(255)));
        pp_st_s16((blit + 28 /*Blit.top*/), ((s16)((-1))));
        pp_st_s16((blit + 30 /*Blit.bot*/), ((s16)((-1))));
        pp_st_s16((blit + 32 /*Blit.left*/), ((s16)((-1))));
        pp_st_s16((blit + 34 /*Blit.right*/), ((s16)((-1))));
        pp_st_s16((blit + 36 /*Blit.color*/), ((s16)((-1))));
    }
}

PPRet pp_thunk_collision_sound_play(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_collision_sound_play((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_collision_sound_play = { "collision_sound_play", 0x800B362Cu, "i", 'v', 32, pp_thunk_collision_sound_play, 'g' };
