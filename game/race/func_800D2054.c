/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800D2054
 *   ROM addr : 0x800D2054   size: 212 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/func_800D2054.c (byte-matched; lock src/blob/func_800D2054.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800D2054.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800D2054(s32 player, f32 time);

/* func_800D2054 @ 0x800D2054: mechanically ported by port.py */
void pp_func_800D2054(s32 player, f32 time)
{
    {
        s32 i;
        if ((((!((pp_ld_s32(0x801174B4u) & 8))) && (pp_ld_s32(0x8014A110u) != 1)) && (player < ((s32)(pp_ld_s16(0x8014A108u))))))
            {
                pp_st_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))) * 4u), time);
                for ((i = (s32)(0)); (i < ((s32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))))); (i++))
                    {
                        ({ u32 _t1 = ((0x80149A78u + (u32)(player) * 32u) + (u32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)(pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(i) * 4u))))); });
                    }
                if ((pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))) * 4u)) < pp_ld_f32((0x80144DA8u + (u32)(player) * 4u))))
                    {
                        pp_st_f32((0x80144DA8u + (u32)(player) * 4u), pp_ld_f32(((0x80149A78u + (u32)(player) * 32u) + (u32)(pp_ld_u8((0x80144018u + (u32)(player) * 1u))) * 4u)));
                    }
                ({ u32 _t2 = (0x80144018u + (u32)(player) * 1u); u8 _o = pp_ld_u8(_t2); u8 _n = (u8)(_o + 1); pp_st_u8(_t2, _n); _o; });
            }
    }
}

PPRet pp_thunk_func_800D2054(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800D2054((s32)a[0].v.i, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_func_800D2054 = { "func_800D2054", 0x800D2054u, "if", 'v', 32, pp_thunk_func_800D2054, 'g' };
