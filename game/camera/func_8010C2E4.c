/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_8010C2E4
 *   ROM addr : 0x8010C2E4   size: 356 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_8010C2E4.c (byte-matched; lock src/blob/func_8010C2E4.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_8010C2E4.c (see docs/058). */
#include "pp_rt.h"

s32 pp_func_8010C2E4(u32 cam, u32 player, s32 arg2, s32 arg3);

/* func_8010C2E4 @ 0x8010C2E4: mechanically ported by port.py */
s32 pp_func_8010C2E4(u32 cam, u32 player, s32 arg2, s32 arg3)
{
    {
        s32 idx;
        u32 car;
        u32 ctl;
        u32 sc;
        s32 id;
        u16 f0;
        u16 f1;
        u16 f2;
        u16 f3;
        (idx = (s32)(((s32)(pp_ld_s16(player)))));
        (car = (u32)((0x8014A250u + (u32)(idx) * 2056u)));
        if (((((s32)(pp_ld_s8((car + 1600 /*Car.b640*/)))) != 0) || (((s32)(pp_ld_s16((car + 1732 /*Car.s6C4*/)))) >= 0)))
            {
                return 0;
            }
        if ((cam == ((u32)((((u32)(0)))))))
            {
                ;
            }
        (ctl = (u32)(pp_ld_u32((cam + 108 /*Camera.ctl*/))));
        (sc = (u32)(pp_ld_u32((ctl + 0 /*CamCtl.scene*/))));
        (id = (s32)(((s32)(pp_ld_s16((sc + 22 /*CamScene.id*/))))));
        (id = (s32)((s32)id << (11)));
        (f0 = (u16)(pp_ld_u16(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((car + 1440 /*Car.wheelPoly*/) + (u32)(0) * 2u))) * 24u) + 2 /*Poly24.flags*/))));
        (f1 = (u16)(pp_ld_u16(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((car + 1440 /*Car.wheelPoly*/) + (u32)(1) * 2u))) * 24u) + 2 /*Poly24.flags*/))));
        (f2 = (u16)(pp_ld_u16(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((car + 1440 /*Car.wheelPoly*/) + (u32)(2) * 2u))) * 24u) + 2 /*Poly24.flags*/))));
        (f3 = (u16)(pp_ld_u16(((pp_ld_u32(0x801497F8u) + (u32)(pp_ld_u16(((car + 1440 /*Car.wheelPoly*/) + (u32)(3) * 2u))) * 24u) + 2 /*Poly24.flags*/))));
        if ((((((((((s32)(f0)) & 32)) && (((((s32)(f0)) & 63488)) == id))) || ((((((s32)(f1)) & 32)) && (((((s32)(f1)) & 63488)) == id)))) || ((((((s32)(f2)) & 32)) && (((((s32)(f2)) & 63488)) == id)))) || ((((((s32)(f3)) & 32)) && (((((s32)(f3)) & 63488)) == id)))))
            {
                if (((((pp_ld_u32((sc + 16 /*CamScene.flags*/)) >> 24)) == ((u32)(0))) || ((pp_ld_u32((sc + 16 /*CamScene.flags*/)) & ((u32)(16384))))))
                    {
                        ({ u32 _t1 = (sc + 16 /*CamScene.flags*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(((u32)(512))))); });
                    }
                ({ u32 _t2 = (sc + 16 /*CamScene.flags*/); pp_st_u32(_t2, (u32)((u32)pp_ld_u32(_t2) | (u32)(((u32)((1 << ((((idx + 24))) & 31))))))); });
            }
        else
            {
                ({ u32 _t3 = (sc + 16 /*CamScene.flags*/); pp_st_u32(_t3, (u32)((u32)pp_ld_u32(_t3) & (u32)(((u32)((~((1 << ((((idx + 24))) & 31))))))))); });
            }
        return 0;
    }
}

PPRet pp_thunk_func_8010C2E4(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_8010C2E4((u32)a[0].v.i, (u32)a[1].v.i, (s32)a[2].v.i, (s32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_8010C2E4 = { "func_8010C2E4", 0x8010C2E4u, "iiii", 'i', 32, pp_thunk_func_8010C2E4, 'g' };
