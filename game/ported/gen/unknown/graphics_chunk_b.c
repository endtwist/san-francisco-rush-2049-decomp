/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : graphics_chunk_b
 *   ROM addr : 0x800F4B8C   size: 520 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/graphics_chunk_b.c (byte-matched; lock src/blob/graphics_chunk_b.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/graphics_chunk_b.c (see docs/058). */
#include "pp_rt.h"

void pp_graphics_chunk_b(void);

/* graphics_chunk_b @ 0x800F4B8C: mechanically ported by port.py */
void pp_graphics_chunk_b(void)
{
    {
        s32 player;
        s32 which;
        s32 table = (s32)((((s32)(pp_ld_s8(0x8014978Cu))) - 18));
        u32 record;
        u32 stats;
        u32 model;
        for ((player = (s32)(0)); (player < ((s32)(pp_ld_s16(0x8014A108u)))); (player++))
            {
                (record = (u32)((0x8014A118u + (u32)(player) * 76u)));
                if ((pp_ld_u32((record + 72 /*Player.handle*/)) == ((u32)(0))))
                    pp_st_u32((record + 72 /*Player.handle*/), ((u32)((0x80146150u + (u32)(pp_ld_u8((record + 1 /*Player.selector*/))) * 4u))));
                if ((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) == ((u32)(0))))
                    return;
                for ((which = (s32)(0)); (which < 2); (which++))
                    {
                        if ((which == 0))
                            (stats = (u32)(((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)((table * 24)) * 1u)) + (u32)(1644) * 1u))))));
                        else
                            (stats = (u32)((0x801515F8u + (u32)(table) * 24u)));
                        (model = (u32)((0x80152818u + (u32)(pp_ld_u8((record + 0 /*Player.index*/))) * 952u)));
                        ({ u32 _t1 = (stats + 8 /*Stats24.total*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((model + 240 /*Model952.time*/))))); });
                        ({ u32 _t2 = (stats + 12 /*Stats24.count*/); u16 _o = pp_ld_u16(_t2); u16 _n = (u16)(_o + 1); pp_st_u16(_t2, _n); _o; });
                        if ((((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u)))) == 1))
                            {
                                ({ u32 _t3 = (stats + 14 /*Stats24.finished*/); u16 _o = pp_ld_u16(_t3); u16 _n = (u16)(_o + 1); pp_st_u16(_t3, _n); _o; });
                                if (((pp_ld_f32((stats + 4 /*Stats24.minimum*/)) == 0x0.0p+0f) || (pp_ld_f32((model + 240 /*Model952.time*/)) < pp_ld_f32((stats + 4 /*Stats24.minimum*/)))))
                                    pp_st_f32((stats + 4 /*Stats24.minimum*/), pp_ld_f32((model + 240 /*Model952.time*/)));
                            }
                        ({ u32 _t4 = (stats + 16 /*Stats24.sum*/); pp_st_u16(_t4, (u16)((s32)pp_ld_u16(_t4) + (s32)(((s32)(pp_ld_u16((record + 64 /*Player.count*/))))))); });
                        if (pp_ld_s8(0x80142760u))
                            {
                                ({ u32 _t5 = (stats + 18 /*Stats24.enabled*/); u16 _o = pp_ld_u16(_t5); u16 _n = (u16)(_o + 1); pp_st_u16(_t5, _n); _o; });
                                if ((((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u)))) == 1))
                                    ({ u32 _t6 = (stats + 20 /*Stats24.enabled_finished*/); u16 _o = pp_ld_u16(_t6); u16 _n = (u16)(_o + 1); pp_st_u16(_t6, _n); _o; });
                            }
                    }
                pp_call_v(0x800CD8ECu, "ii", "func_800CD8EC", 2, pp_ai((u32)(pp_ld_u32((record + 72 /*Player.handle*/)))), pp_ai((u32)(((u8)(pp_ld_s8(0x8014978Cu))))));
            }
    }
}

PPRet pp_thunk_graphics_chunk_b(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_graphics_chunk_b();
    return r;
}
const PPPortInfo pp_info_graphics_chunk_b = { "graphics_chunk_b", 0x800F4B8Cu, "", 'v', 32, pp_thunk_graphics_chunk_b, 'g' };
