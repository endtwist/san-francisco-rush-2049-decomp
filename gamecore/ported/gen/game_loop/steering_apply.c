/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : steering_apply
 *   ROM addr : 0x8010C6C8   size: 260 bytes   image: game (0x80086A50)
 *   subsystem: game_loop
 *   source   : SFRush2049-decomp/src/blob/steering_apply.c (byte-matched; lock src/blob/steering_apply.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/steering_apply.c (see docs/058). */
#include "pp_rt.h"

s32 pp_steering_apply(u32 player_index, u32 point, u32 radius_in, u32 radial_error);

/* steering_apply @ 0x8010C6C8: mechanically ported by port.py */
s32 pp_steering_apply(u32 player_index, u32 point, u32 radius_in, u32 radial_error)
{
    PP_FRAME(_fp, 24);
    {
        f32 distance_squared;
        f32 gap;
        u32 player;
        s16 index;
        f32 radius;
        (index = (s16)(pp_ld_s16(player_index)));
        (player = (u32)((0x80152818u + (u32)(index) * 952u)));
        (radius = (f32)(pp_ld_f32(radius_in)));
        if ((!pp_ld_s8(((0x8014AA3Au + (u32)(index) * 2056u) + 0 /*ProximityEnabled.enabled*/))))
            return 0;
        {
            pp_st_f32(((_fp + 12) + (u32)(0) * 4u), pp_ld_f32((point + (u32)(0) * 4u)));
            pp_st_f32(((_fp + 12) + (u32)(1) * 4u), pp_ld_f32((point + (u32)(1) * 4u)));
            pp_st_f32(((_fp + 12) + (u32)(2) * 4u), pp_ld_f32((point + (u32)(2) * 4u)));
        }
        ;
        {
            pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((player + 8 /*ProximityPlayer.position*/) + (u32)(0) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((player + 8 /*ProximityPlayer.position*/) + (u32)(1) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))));
            pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((player + 8 /*ProximityPlayer.position*/) + (u32)(2) * 4u)) - pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))));
        }
        ;
        (distance_squared = (f32)((((pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))))));
        (radius = (f32)((f32)radius + (f32)(0x1.c000000000000p+1f)));
        (gap = (f32)((distance_squared - (radius * radius))));
        if (radial_error)
            pp_st_f32(radial_error, gap);
        return ((gap <= 0x0.0p+0f));
    }
}

PPRet pp_thunk_steering_apply(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.i = (u32)(s32)pp_steering_apply((u32)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_steering_apply = { "steering_apply", 0x8010C6C8u, "iiii", 'i', 32, pp_thunk_steering_apply, 'g' };
