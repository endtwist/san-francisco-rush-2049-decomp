/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : linear_interp
 *   ROM addr : 0x800F7C20   size: 528 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/linear_interp.c (byte-matched; lock src/blob/linear_interp.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/linear_interp.c (see docs/058). */
#include "pp_rt.h"

void pp_linear_interp(s32 player, s32 bit);

/* linear_interp @ 0x800F7C20: mechanically ported by port.py */
void pp_linear_interp(s32 player, s32 bit)
{
    {
        u32 record;
        u32 mask;
        if ((pp_ld_u32(0x801174B4u) & ((u32)(8))))
            return;
        if (((((s32)(pp_ld_s8(0x8014978Cu))) >= 0) && (((s32)(pp_ld_s8(0x8014978Cu))) < 6)))
            {
                (record = (u32)((0x8014A118u + (u32)(player) * 76u)));
                if ((pp_ld_u32((record + 72 /*Player.handle*/)) == ((u32)(0))))
                    {
                        (mask = (u32)((1u << ((bit) & 31))));
                        ({ u32 _t1 = ((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((0x80146150u + (u32)(pp_ld_u8((record + 1 /*Player.selector*/))) * 4u)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(((96) * ((s32)(pp_ld_s8(0x8014978Cu))))) * 1u)) + (u32)((232)) * 1u)))); pp_st_u16(_t1, (u16)((u32)pp_ld_u16(_t1) | (u32)(mask))); });
                        ({ u32 _t2 = ((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((0x80146150u + (u32)(pp_ld_u8((record + 1 /*Player.selector*/))) * 4u)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(((96) * ((s32)(pp_ld_s8(0x8014978Cu))))) * 1u)) + (u32)((808)) * 1u)))); pp_st_u16(_t2, (u16)((u32)pp_ld_u16(_t2) | (u32)(mask))); });
                    }
                else
                    if ((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) != ((u32)(0))))
                        {
                            (mask = (u32)((1u << ((bit) & 31))));
                            ({ u32 _t3 = ((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(((96) * ((s32)(pp_ld_s8(0x8014978Cu))))) * 1u)) + (u32)((232)) * 1u)))); pp_st_u16(_t3, (u16)((u32)pp_ld_u16(_t3) | (u32)(mask))); });
                            ({ u32 _t4 = ((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(((96) * ((s32)(pp_ld_s8(0x8014978Cu))))) * 1u)) + (u32)((808)) * 1u)))); pp_st_u16(_t4, (u16)((u32)pp_ld_u16(_t4) | (u32)(mask))); });
                            pp_call_v(0x800CD798u, "ii", "func_800CD798", 2, pp_ai((u32)(pp_ld_u32((record + 72 /*Player.handle*/)))), pp_ai((u32)(((u8)(pp_ld_s8(0x8014978Cu))))));
                        }
            }
        else
            if (((((s32)(pp_ld_s8(0x8014978Cu))) >= 14) && (((s32)(pp_ld_s8(0x8014978Cu))) < 18)))
                {
                    (record = (u32)((0x8014A118u + (u32)(player) * 76u)));
                    if ((pp_ld_u32((record + 72 /*Player.handle*/)) == ((u32)(0))))
                        {
                            ({ u32 _t5 = ((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((0x80146150u + (u32)(pp_ld_u8((record + 1 /*Player.selector*/))) * 4u)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(((64) * ((s32)(pp_ld_s8(0x8014978Cu))))) * 1u)) + (u32)((456)) * 1u)))); pp_st_u16(_t5, (u16)((u32)pp_ld_u16(_t5) | (u32)((1u << ((bit) & 31))))); });
                        }
                    else
                        {
                            ({ u32 _t6 = ((u32)((((u32)(((u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((pp_ld_u32((record + 72 /*Player.handle*/)) + 0 /*Handle.object*/)) + 44 /*Object.resource*/)) + 0 /*Resource.data*/))) + (u32)(((64) * ((s32)(pp_ld_s8(0x8014978Cu))))) * 1u)) + (u32)((456)) * 1u)))); pp_st_u16(_t6, (u16)((u32)pp_ld_u16(_t6) | (u32)((1u << ((bit) & 31))))); });
                            pp_call_v(0x800CD798u, "ii", "func_800CD798", 2, pp_ai((u32)(pp_ld_u32((record + 72 /*Player.handle*/)))), pp_ai((u32)(((u8)(pp_ld_s8(0x8014978Cu))))));
                        }
                }
    }
}

PPRet pp_thunk_linear_interp(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_linear_interp((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_linear_interp = { "linear_interp", 0x800F7C20u, "ii", 'v', 32, pp_thunk_linear_interp, 'g' };
