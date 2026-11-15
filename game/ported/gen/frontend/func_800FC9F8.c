/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800FC9F8
 *   ROM addr : 0x800FC9F8   size: 1016 bytes   image: game (0x80086A50)
 *   subsystem: frontend
 *   source   : SFRush2049-decomp/src/blob/func_800FC9F8.c (byte-matched; lock src/blob/func_800FC9F8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800FC9F8.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800FC9F8(void);

/* func_800FC9F8 @ 0x800FC9F8: mechanically ported by port.py */
void pp_func_800FC9F8(void)
{
    PP_FRAME(_fp, 8);
    {
        s32 slot;
        s32 i;
        u32 list;
        for ((slot = (s32)(0)); (slot < 4); (slot++))
            {
                (list = (u32)(pp_ld_u32((0x80114628u + (u32)(slot) * 4u))));
                if ((list != ((u32)(0))))
                    {
                        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), 0x0.0p+0f);
                        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), 0x0.0p+0f);
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((list + 0 /*.count*/))))); (i++))
                            {
                                ({ u32 _t1 = (((list + 20 /*.pts*/) + (u32)(i) * 20u) + 0 /*.x*/); pp_st_s16(_t1, pp_cv_s16((f32)pp_ld_s16(_t1) + (f32)(((pp_ld_f32(((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(slot) * 56u) + 16 /*.dx*/)) * pp_ld_f32(0x8002EB94u)) * ((f32)(((((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 16 /*.width*/)))) << 5)))))))); });
                                ({ u32 _t2 = (((list + 20 /*.pts*/) + (u32)(i) * 20u) + 2 /*.y*/); pp_st_s16(_t2, pp_cv_s16((f32)pp_ld_s16(_t2) + (f32)(((pp_ld_f32(((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(slot) * 56u) + 20 /*.dy*/)) * pp_ld_f32(0x8002EB94u)) * ((f32)(((((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 18 /*.height*/)))) << 5)))))))); });
                            }
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((list + 0 /*.count*/))))); (i++))
                            {
                                if ((((s32)(pp_ld_s16((((list + 20 /*.pts*/) + (u32)(i) * 20u) + 0 /*.x*/)))) >= (((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 16 /*.width*/)))) << 5)))
                                    {
                                        ({ u32 _t3 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)(0x1.0000000000000p+0f))); });
                                    }
                                if ((((s32)(pp_ld_s16((((list + 20 /*.pts*/) + (u32)(i) * 20u) + 0 /*.x*/)))) <= ((-((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 16 /*.width*/))))) << 5)))
                                    {
                                        ({ u32 _t4 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(0x1.0000000000000p+0f))); });
                                    }
                                if ((((s32)(pp_ld_s16((((list + 20 /*.pts*/) + (u32)(i) * 20u) + 2 /*.y*/)))) >= (((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 18 /*.height*/)))) << 5)))
                                    {
                                        ({ u32 _t5 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) - (f32)(0x1.0000000000000p+0f))); });
                                    }
                                if ((((s32)(pp_ld_s16((((list + 20 /*.pts*/) + (u32)(i) * 20u) + 2 /*.y*/)))) <= (((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 18 /*.height*/)))) << 5)))
                                    {
                                        ({ u32 _t6 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(0x1.0000000000000p+0f))); });
                                    }
                            }
                        if ((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) == (-0x1.0000000000000p+2f)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((f32)(((-((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 16 /*.width*/))))) << 5))));
                            }
                        else
                            if ((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) == 0x1.0000000000000p+2f))
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((f32)((((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 16 /*.width*/)))) << 5))));
                                }
                            else
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((f32)(0)));
                                }
                        if ((pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) == (-0x1.0000000000000p+2f)))
                            {
                                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((f32)(((-((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 18 /*.height*/))))) << 5))));
                            }
                        else
                            if ((pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) == 0x1.0000000000000p+2f))
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((f32)((((s32)(pp_ld_u16((pp_ld_u32(0x80114638u) + 18 /*.height*/)))) << 5))));
                                }
                            else
                                {
                                    pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((f32)(0)));
                                }
                        for ((i = (s32)(0)); (i < ((s32)(pp_ld_s16((list + 0 /*.count*/))))); (i++))
                            {
                                ({ u32 _t7 = (((list + 20 /*.pts*/) + (u32)(i) * 20u) + 0 /*.x*/); pp_st_s16(_t7, pp_cv_s16((f32)pp_ld_s16(_t7) + (f32)(pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))))); });
                                ({ u32 _t8 = (((list + 20 /*.pts*/) + (u32)(i) * 20u) + 2 /*.y*/); pp_st_s16(_t8, pp_cv_s16((f32)pp_ld_s16(_t8) + (f32)(pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))))); });
                                pp_st_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(slot) * 56u) + 24 /*.xs*/) + (u32)(i) * 4u), ((f32)(pp_ld_s16((((list + 20 /*.pts*/) + (u32)(i) * 20u) + 0 /*.x*/)))));
                                pp_st_f32((((((0x80114264u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 224u) + 0 /*.slot*/) + (u32)(slot) * 56u) + 40 /*.ys*/) + (u32)(i) * 4u), ((f32)(pp_ld_s16((((list + 20 /*.pts*/) + (u32)(i) * 20u) + 2 /*.y*/)))));
                            }
                        pp_st_s32((0x8011463Cu + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 4u), 1);
                    }
            }
    }
}

PPRet pp_thunk_func_800FC9F8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800FC9F8();
    return r;
}
const PPPortInfo pp_info_func_800FC9F8 = { "func_800FC9F8", 0x800FC9F8u, "", 'v', 32, pp_thunk_func_800FC9F8, 'g' };
