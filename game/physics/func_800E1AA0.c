/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E1AA0
 *   ROM addr : 0x800E1AA0   size: 400 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E1AA0.c (byte-matched; lock src/blob/func_800E1AA0.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E1AA0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E1AA0(u32 m);

/* func_800E1AA0 @ 0x800E1AA0: mechanically ported by port.py */
void pp_func_800E1AA0(u32 m)
{
    {
        f32 scale;
        f32 speed;
        if ((!((pp_ld_s32((m + 2004 /*Car.flags2004*/)) & 16))))
            {
                if (((pp_ld_s32((m + 1548 /*Car.w1548*/)) != 8) || (pp_ld_s32((m + 1552 /*Car.w1552*/)) != 8)))
                    {
                        (scale = (f32)(pp_ld_f32((m + 1452 /*Car.f1452*/))));
                        (scale = (f32)((f32)scale + (f32)((pp_ld_f32((m + 980 /*Car.f980*/)) * 0x1.0000000000000p-1f))));
                        if ((scale > 0x1.0000000000000p+0f))
                            {
                                (scale = (f32)(0x1.0000000000000p+0f));
                            }
                        (speed = (f32)(pp_ld_f32((m + 1008 /*Car.f1008*/))));
                        if ((speed > 0x1.9000000000000p+6f))
                            {
                                ({ u32 _t1 = (m + 320 /*Car.f320*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(((pp_ld_f32((m + 1824 /*Car.f1824*/)) * 0x1.7700000000000p+13f) * scale)))); });
                            }
                        else
                            {
                                ({ u32 _t2 = (m + 320 /*Car.f320*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) - (f32)((((pp_ld_f32((m + 1824 /*Car.f1824*/)) * speed) * 0x1.e000000000000p+6f) * scale)))); });
                            }
                    }
                if ((!((pp_ld_f32((m + 72 /*Car.f72*/)) < ((f32)(0))))))
                    {
                        if ((((s32)(pp_ld_s16((m + 1994 /*Car.h1994*/)))) != 0))
                            {
                                if (((pp_ld_f32((m + 64 /*Car.f64*/)) * pp_ld_f32((m + 80 /*Car.f80*/))) > 0x0.0p+0f))
                                    {
                                        ({ u32 _t3 = (m + 320 /*Car.f320*/); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)((pp_ld_f32((m + 64 /*Car.f64*/)) * 0x1.9000000000000p+6f)))); });
                                    }
                            }
                        else
                            {
                                if ((((pp_ld_f32((m + 64 /*Car.f64*/)) * pp_ld_f32((m + 80 /*Car.f80*/))) > 0x0.0p+0f) && (pp_ld_f32((m + 980 /*Car.f980*/)) < 0x1.0000000000000p-1f)))
                                    {
                                        ({ u32 _t4 = (m + 320 /*Car.f320*/); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) - (f32)(((pp_ld_f32((m + 64 /*Car.f64*/)) * 0x1.9000000000000p+6f) * pp_ld_f32((pp_ld_u32((m + 4 /*Car.sub*/)) + 36 /*Sub.f36*/)))))); });
                                    }
                            }
                    }
            }
    }
}

PPRet pp_thunk_func_800E1AA0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E1AA0((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E1AA0 = { "func_800E1AA0", 0x800E1AA0u, "i", 'v', 32, pp_thunk_func_800E1AA0, 'g' };
