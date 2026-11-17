/*
 * target_pickup_collect — handles a car collecting a pickup target.
 *
 * Clears flag bit 4 of the target. If the car's state byte (0x80152B74 +
 * slot * 952) is non-negative and track_coin_collected accepts the pickup
 * number, it calls track_coin_mark_collected for the player, hides the target's two scene
 * nodes for that car, clears the car's bit in the missing mask (+72) and, when
 * the mask becomes 0, flags the target 0x80 (finished). It then plays the
 * pickup sound.
 *
 * ROM: 0x8010DF90 (364 bytes)
 */
#include "pp_rt.h"
#include "rom_calls.h"

void pp_target_pickup_collect(u32 arg0);

/* target_pickup_collect @ 0x8010DF90 */
void pp_target_pickup_collect(u32 arg0)
{
    {
        s8 temp_a2;
        u32 temp_s1;
        temp_a2 = pp_ld_s8(arg0 + 92 * 1u);
        pp_st_u8(arg0 + 4 * 1u, (u8)(pp_ld_u8(arg0 + 4 * 1u) & 65531));
        temp_s1 = pp_ld_u32(arg0 + 108 * 1u);
        if (pp_ld_s8(0x80152B74u + (u32)(temp_a2 * 952) * 1u) >= 0 && track_coin_collected((s32)temp_a2, (s32)pp_ld_u16(temp_s1 + 74 * 1u)) == 0)
            {
                track_coin_mark_collected((s32)pp_ld_s8(arg0 + 92 * 1u), (s32)pp_ld_u16(temp_s1 + 74 * 1u));
                scene_node_hide(pp_ld_s32(arg0 + 12 * 1u), 1, 1 << (pp_ld_s8(0x80152B74u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 952) * 1u) & 31));
                scene_node_hide(pp_ld_s32(temp_s1 + 0 * 1u), 1, 1 << (pp_ld_s8(0x80152B74u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 952) * 1u) & 31));
                if (pp_st_u16(temp_s1 + 72 * 1u, (u16)(pp_ld_u16(temp_s1 + 72 * 1u) & ~(1 << (pp_ld_s8(0x80152B74u + (u32)(pp_ld_s8(arg0 + 92 * 1u) * 952) * 1u) & 31)))) == 0)
                    {
                        pp_st_u8(arg0 + 4 * 1u, (u8)(pp_ld_u8(arg0 + 4 * 1u) | 128));
                    }
                pp_call_v(0x800FEA00u, "iiii", "car_sfx_play_at", 4, pp_ai((u32)pp_ld_s32(0x8011754Cu + (u32)(pp_ld_s16(arg0 + 16 * 1u) * 48) * 1u)), pp_ai((u32)(s32)pp_ld_s8(arg0 + 92 * 1u)), pp_ai(arg0 + 56 * 1u), pp_ai(2));
            }
    }
}

PPRet pp_thunk_target_pickup_collect(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_target_pickup_collect(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_target_pickup_collect = { "target_pickup_collect", 0x8010DF90u, "i", 'v', 32, pp_thunk_target_pickup_collect, 'g' };
