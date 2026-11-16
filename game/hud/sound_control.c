/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : sound_control
 *   ROM addr : 0x800B37E8   size: 468 bytes   image: game (0x80086A50)
 *   subsystem: audio
 *   source   : SFRush2049-decomp/src/blob/sound_control.c (byte-matched; lock src/blob/sound_control.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/sound_control.c (see docs/058). */
#include "pp_rt.h"

u32 pp_sound_control(s16 ulx, s16 uly, u32 mblit, s16 nblits);

/* sound_control @ 0x800B37E8: mechanically ported by port.py */
u32 pp_sound_control(s16 ulx, s16 uly, u32 mblit, s16 nblits)
{
    {
        u32 rootblit;
        u32 lastblit;
        u32 curblit;
        s32 i;
        if ((((s32)(nblits)) <= 0))
            return ((u32)(0));
        (rootblit = (u32)(((u32)(0))));
        (lastblit = (u32)(((u32)(0))));
        for ((i = (s32)(0)); (i < ((s32)(nblits))); (i++))
            {
                (curblit = (u32)(pp_call_i(0x800B3704u, "iiii", "func_800B3704", 4, pp_ai((u32)(pp_ld_u32(((mblit + (u32)(i) * 36u) + 0 /*MultiBlit.texname*/)))), pp_ai((u32)((((s32)(ulx)) + ((s32)(pp_ld_s16(((mblit + (u32)(i) * 36u) + 4 /*MultiBlit.dulx*/))))))), pp_ai((u32)((((s32)(uly)) + ((s32)(pp_ld_s16(((mblit + (u32)(i) * 36u) + 6 /*MultiBlit.duly*/))))))), pp_ai((u32)((pp_ld_u32(((mblit + (u32)(i) * 36u) + 32 /*MultiBlit.animid*/)) & 2147483648u))))));
                pp_st_u8((curblit + 24 /*Blit.Alpha*/), ((u8)(pp_ld_u32(((mblit + (u32)(i) * 36u) + 24 /*MultiBlit.alpha*/)))));
                pp_st_u16((curblit + 18 /*Blit.Z*/), ((u16)(pp_ld_u32(((mblit + (u32)(i) * 36u) + 20 /*MultiBlit.zdepth*/)))));
                pp_st_s16((curblit + 32 /*Blit.Left*/), pp_ld_s16(((mblit + (u32)(i) * 36u) + 16 /*MultiBlit.left*/)));
                pp_st_s16((curblit + 28 /*Blit.Top*/), pp_ld_s16(((mblit + (u32)(i) * 36u) + 12 /*MultiBlit.top*/)));
                pp_st_s16((curblit + 34 /*Blit.Right*/), pp_ld_s16(((mblit + (u32)(i) * 36u) + 18 /*MultiBlit.right*/)));
                pp_st_s16((curblit + 30 /*Blit.Bot*/), pp_ld_s16(((mblit + (u32)(i) * 36u) + 14 /*MultiBlit.bot*/)));
                if ((((s32)(pp_ld_s16(((mblit + (u32)(i) * 36u) + 8 /*MultiBlit.width*/)))) >= 0))
                    pp_st_s16((curblit + 20 /*Blit.Width*/), pp_ld_s16(((mblit + (u32)(i) * 36u) + 8 /*MultiBlit.width*/)));
                if ((((s32)(pp_ld_s16(((mblit + (u32)(i) * 36u) + 10 /*MultiBlit.height*/)))) >= 0))
                    pp_st_s16((curblit + 22 /*Blit.Height*/), pp_ld_s16(((mblit + (u32)(i) * 36u) + 10 /*MultiBlit.height*/)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(curblit)));
                if (pp_ld_u32(((mblit + (u32)(i) * 36u) + 28 /*MultiBlit.animfunc*/)))
                    {
                        pp_st_u32((curblit + 44 /*Blit.AnimID*/), (pp_ld_u32(((mblit + (u32)(i) * 36u) + 32 /*MultiBlit.animid*/)) & 2147483647u));
                        if ((pp_ld_u32(((mblit + (u32)(i) * 36u) + 0 /*MultiBlit.texname*/)) == ((u32)(((u32)((-1)))))))
                            {
                                pp_st_u32((curblit + 8 /*Blit.Info*/), ((u32)(pp_ld_u32(((mblit + (u32)(i) * 36u) + 28 /*MultiBlit.animfunc*/)))));
                                pp_st_u32((curblit + 4 /*Blit.Image*/), ((u32)(curblit)));
                                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(curblit)));
                            }
                        else
                            {
                                pp_st_u32((curblit + 40 /*Blit.AnimFunc*/), pp_ld_u32(((mblit + (u32)(i) * 36u) + 28 /*MultiBlit.animfunc*/)));
                                if ((!((s32)pp_call_i((u32)(pp_ld_u32((curblit + 40 /*Blit.AnimFunc*/))), "i", "indirect", 1, pp_ai((u32)(curblit))))))
                                    {
                                        pp_call_v(0x800B358Cu, "i", "sound_stop", 1, pp_ai((u32)(curblit)));
                                        return rootblit;
                                    }
                            }
                    }
                if ((i == 0))
                    (rootblit = (u32)(curblit));
                else
                    pp_st_u32((lastblit + 60 /*Blit.child*/), curblit);
                (lastblit = (u32)(curblit));
            }
        return rootblit;
    }
}

PPRet pp_thunk_sound_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)pp_sound_control((s16)a[0].v.i, (s16)a[1].v.i, (u32)a[2].v.i, (s16)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_sound_control = { "sound_control", 0x800B37E8u, "iiii", 'i', 32, pp_thunk_sound_control, 'g' };
