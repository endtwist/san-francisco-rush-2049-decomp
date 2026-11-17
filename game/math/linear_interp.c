/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : linear_interp
 *   ROM addr : 0x800F7C20   size: 528 bytes   image: game (0x80086A50)
 *   subsystem: ai
 *   source   : SFRush2049-decomp/src/blob/linear_interp.c (byte-matched; lock src/blob/linear_interp.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/math/linear_interp.c (see docs/058). */
#include "pp_rt.h"

void pp_linear_interp(s32 player, s32 bit);

/* linear_interp @ 0x800F7C20: mechanically ported by port.py */
void pp_linear_interp(s32 player, s32 bit)
{
    {
        u32 record;
        u32 mask;
        if (pp_ld_u32(0x801174B4u) & 8)
            return;
        if (pp_ld_s8(0x8014978Cu) >= 0 && pp_ld_s8(0x8014978Cu) < 6)
            {
                record = 0x8014A118u + (u32)player * 76u;
                if (pp_ld_u32(record + 72 /*Player.handle*/) == 0)
                    {
                        mask = 1u << (bit & 31);
                        ({ u32 _t1 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 232 * 1u; pp_st_u16(_t1, (u16)(pp_ld_u16(_t1) | mask)); });
                        ({ u32 _t2 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 808 * 1u; pp_st_u16(_t2, (u16)(pp_ld_u16(_t2) | mask)); });
                    }
                else
                    if (pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) != 0)
                        {
                            mask = 1u << (bit & 31);
                            ({ u32 _t3 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 232 * 1u; pp_st_u16(_t3, (u16)(pp_ld_u16(_t3) | mask)); });
                            ({ u32 _t4 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(96 * pp_ld_s8(0x8014978Cu)) * 1u + 808 * 1u; pp_st_u16(_t4, (u16)(pp_ld_u16(_t4) | mask)); });
                            pp_call_v(0x800CD798u, "ii", "profile_coins_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)pp_ld_s8(0x8014978Cu)));
                        }
            }
        else
            if (pp_ld_s8(0x8014978Cu) >= 14 && pp_ld_s8(0x8014978Cu) < 18)
                {
                    record = 0x8014A118u + (u32)player * 76u;
                    if (pp_ld_u32(record + 72 /*Player.handle*/) == 0)
                        {
                            ({ u32 _t5 = pp_ld_u32(pp_ld_u32(pp_ld_u32(0x80146150u + pp_ld_u8(record + 1 /*Player.selector*/) * 4u) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(64 * pp_ld_s8(0x8014978Cu)) * 1u + 456 * 1u; pp_st_u16(_t5, (u16)(pp_ld_u16(_t5) | (1u << (bit & 31)))); });
                        }
                    else
                        {
                            ({ u32 _t6 = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(record + 72 /*Player.handle*/) + 0 /*Handle.object*/) + 44 /*Object.resource*/) + 0 /*Resource.data*/) + (u32)(64 * pp_ld_s8(0x8014978Cu)) * 1u + 456 * 1u; pp_st_u16(_t6, (u16)(pp_ld_u16(_t6) | (1u << (bit & 31)))); });
                            pp_call_v(0x800CD798u, "ii", "profile_coins_commit", 2, pp_ai(pp_ld_u32(record + 72 /*Player.handle*/)), pp_ai((u8)pp_ld_s8(0x8014978Cu)));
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
