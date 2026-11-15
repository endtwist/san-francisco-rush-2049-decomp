/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_80109A60
 *   ROM addr : 0x80109A60   size: 1268 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_80109A60.c (byte-matched; lock src/blob/func_80109A60.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_80109A60.c (see docs/058). */
#include "pp_rt.h"

static s32 pp_Hidden(u32 blt, s32 hide);
s32 pp_func_80109A60(u32 blt);

static /* Hidden @ 0x00000000: mechanically ported by port.py */
s32 pp_Hidden(u32 blt, s32 hide)
{
    {
        if ((hide != ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))))))
            {
                pp_st_s8((blt + 26 /*Blit.Hide*/), ((s8)(hide)));
                pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
            }
        return ((s32)(pp_ld_s8((blt + 26 /*Blit.Hide*/))));
    }
}

/* func_80109A60 @ 0x80109A60: mechanically ported by port.py */
s32 pp_func_80109A60(u32 blt)
{
    {
        u32 m;
        u32 car;
        s16 b;
        s16 flash;
        s16 slot;
        s16 size;
        u32 id;
        s32 world_width;
        s32 world_height;
        s32 map_width;
        s32 map_height;
        s32 xo;
        s32 yo;
        (id = (u32)(pp_ld_u32((blt + 44 /*Blit.AnimID*/))));
        (slot = (s16)(((s16)(pp_ld_s8((0x80142DB4u + (u32)((id & ((u32)(15)))) * 1u))))));
        if (pp_Hidden(blt, (((((s32)(pp_ld_s16(0x80151AD0u))) >= 5) || (((s32)(slot)) == (-1))) || (!pp_ld_s8(0x80156BDCu)))))
            return 1;
        (m = (u32)((0x8014A250u + (u32)(slot) * 2056u)));
        (car = (u32)((0x80152818u + (u32)(slot) * 952u)));
        (world_width = (s32)((((s32)(pp_ld_s16((0x801407B4u + 0 /*WorldPoint.x*/)))) - ((s32)(pp_ld_s16((0x801407D4u + 0 /*WorldPoint.x*/)))))));
        (world_height = (s32)((((s32)(pp_ld_s16((0x801407B4u + 4 /*WorldPoint.z*/)))) - ((s32)(pp_ld_s16((0x801407D4u + 4 /*WorldPoint.z*/)))))));
        (size = (s16)(pp_ld_s16((blt + 22 /*Blit.Height*/))));
        if ((world_height < world_width))
            {
                (map_width = (s32)((pp_ld_s32(0x801161C4u) - 8)));
                (map_height = (s32)(pp_div_s32(((s32)(((((u32)(world_height)) * ((u32)(((pp_ld_s32(0x801161C4u) - 8)))))))), world_width)));
            }
        else
            {
                (map_height = (s32)((pp_ld_s32(0x801161C4u) - 8)));
                (map_width = (s32)(pp_div_s32(((s32)(((((u32)(world_width)) * ((u32)(((pp_ld_s32(0x801161C4u) - 8)))))))), world_height)));
            }
        (xo = (s32)((pp_div_s32((((pp_ld_s32(0x801161C4u) - map_width) - 8)), 2) + 4)));
        (yo = (s32)((pp_div_s32((((pp_ld_s32(0x801161C4u) - map_height) - 8)), 2) + 4)));
        pp_st_s16((blt + 14 /*Blit.X*/), ((s16)(((pp_ld_s32(((0x801160A8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 8u) + 0 /*MapOrigin.x*/)) + xo) - pp_div_s32(((((s32)(size)) + pp_ld_s32(0x801161C4u))), 2)))));
        pp_st_s16((blt + 16 /*Blit.Y*/), ((s16)(((pp_ld_s32(((0x801160A8u + (u32)((((s32)(pp_ld_s16(0x80151AD0u))) - 1)) * 8u) + 4 /*MapOrigin.y*/)) + yo) - pp_div_s32(((((s32)(size)) + pp_ld_s32(0x801161C4u))), 2)))));
        if (pp_ld_s8(0x80140A04u))
            {
                ({ u32 _t1 = (blt + 14 /*Blit.X*/); pp_st_s16(_t1, pp_cv_s16((f32)pp_ld_s16(_t1) + (f32)(((((pp_ld_f32(((car + 8 /*Car.position*/) + (u32)(0) * 4u)) - ((f32)(((s32)(pp_ld_s16((0x801407D4u + 0 /*WorldPoint.x*/)))))))) * ((f32)(map_width))) / ((f32)(world_width)))))); });
            }
        else
            {
                ({ u32 _t2 = (blt + 14 /*Blit.X*/); pp_st_s16(_t2, pp_cv_s16((f32)pp_ld_s16(_t2) + (f32)(((((f32)(((map_width - 1)))) - ((((pp_ld_f32(((car + 8 /*Car.position*/) + (u32)(0) * 4u)) - ((f32)(((s32)(pp_ld_s16((0x801407D4u + 0 /*WorldPoint.x*/)))))))) * ((f32)(map_width))) / ((f32)(world_width)))))))); });
            }
        ({ u32 _t3 = (blt + 16 /*Blit.Y*/); pp_st_s16(_t3, pp_cv_s16((f32)pp_ld_s16(_t3) + (f32)(((((pp_ld_f32(((car + 8 /*Car.position*/) + (u32)(2) * 4u)) - ((f32)(((s32)(pp_ld_s16((0x801407D4u + 4 /*WorldPoint.z*/)))))))) * ((f32)(map_height))) / ((f32)(world_height)))))); });
        ({ u32 _t4 = ((0x80140BF0u + (u32)(pp_ld_u16((blt + 52 /*Blit.render_slot*/))) * 32u) + 21 /*RenderRec.flags*/); pp_st_u8(_t4, (u8)((s32)pp_ld_u8(_t4) | (s32)(1))); });
        if (size)
            {
            }
        (flash = (s16)(((s16)(((((((s32)(pp_ld_s8((car + 856 /*Car.dead*/)))) || ((s32)(pp_ld_s8((m + 1600 /*Model.crash*/))))) || (!pp_ld_s8((m + 2027 /*Model.collidable*/)))) || ((s32)(pp_ld_s8((m + 2015 /*Model.hide*/))))) || (((s32)(pp_ld_s16((m + 1732 /*Model.hit_target*/)))) != (-1)))))));
        if ((((s32)(pp_ld_s8((car + 857 /*Car.active*/)))) > 0))
            (flash = (s16)(((s16)(0))));
        if ((((s32)(slot)) < ((s32)(pp_ld_s16(0x801543CAu)))))
            {
                pp_st_u8((blt + 24 /*Blit.Alpha*/), ((u8)((((((pp_ld_u32((0x8002E8E8u + 636 /*Clock.tick*/)) & ((u32)(8)))) && ((s32)(flash)))) ? 64 : 255))));
                if ((((s32)(pp_ld_s8((m + 1996 /*Model.mode*/)))) == 2))
                    pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(blt)), pp_ai((u32)(((s32)(slot)))), pp_ai((u32)(((s32)(size)))), pp_ai((u32)(((s32)(size)))));
                else
                    if ((((s32)(pp_ld_s8((m + 1996 /*Model.mode*/)))) == 1))
                        pp_call_v(0x800FE5B0u, "iiii", "stat_race_update", 4, pp_ai((u32)(blt)), pp_ai((u32)(7)), pp_ai((u32)(((s32)(size)))), pp_ai((u32)(((s32)(size)))));
            }
        else
            {
                return pp_Hidden(blt, 1);
            }
        pp_call_v(0x80094EC8u, "i", "Input_ApplyPadConfig", 1, pp_ai((u32)(blt)));
        return 1;
    }
}

PPRet pp_thunk_func_80109A60(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_func_80109A60((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80109A60 = { "func_80109A60", 0x80109A60u, "i", 'i', 32, pp_thunk_func_80109A60, 'g' };
