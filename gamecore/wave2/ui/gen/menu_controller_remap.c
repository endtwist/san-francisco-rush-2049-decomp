/* wave-2 ui (docs/040 A.2/B.4 behavioural identity; gamecore/wave2/ui/STATUS.md)
 *   function : menu_controller_remap
 *   ROM addr : 0x800CF69C   size: 1548 bytes   image: game
 *   source   : SFRush2049-decomp/cloud/work/near_miss_B100/menu_controller_remap_counters.c : menu_controller_remap (attempt, slice)
 *   oracle   : PASS 46/46 differentials on gamecore/wave2/ui/test/cases.txt
 * Written by tools/port2/ui/choose.py from a tools/port/port.py transform (or a
 * hand override in gamecore/wave2/ui/overrides/). Do not edit: fix the override. */
#include "pp_rt.h"

void pp_menu_controller_remap(void);

/* menu_controller_remap @ 0x800CF69C: mechanically ported by port.py */
void pp_menu_controller_remap(void)
{
    PP_FRAME(_fp, 32);
    {
        u32 vehicle;
        u32 model;
        u32 input;
        s16 reset_index;
        s16 car_index;
        s16 player_index;
        s16 owner;
        s16 force;
        s16 j;
        s32 factor;
        if ((pp_ld_f32(0x801543CCu) < 0x1.4000000000000p+2f))
            {
                for ((reset_index = (s16)(((s16)(0)))); (((s32)(reset_index)) < 6); (reset_index++))
                    {
                        pp_st_f32(((0x8014A250u + (u32)(reset_index) * 2056u) + 2008 /*Vehicle2056.timer*/), 0x0.0p+0f);
                        pp_st_f32(((0x80152818u + (u32)(reset_index) * 952u) + 832 /*Model952.start*/), 0x0.0p+0f);
                        pp_st_f32(((0x80152818u + (u32)(reset_index) * 952u) + 868 /*Model952.angle*/), 0x0.0p+0f);
                    }
                return;
            }
        for ((car_index = (s16)(((s16)(0)))); (((s32)(car_index)) < ((s32)(pp_ld_s8(0x80152544u)))); (car_index++))
            {
                (owner = (s16)(pp_ld_s16(((0x8014A250u + (u32)(car_index) * 2056u) + 1990 /*Vehicle2056.owner*/))));
                (vehicle = (u32)((0x8014A250u + (u32)(owner) * 2056u)));
                (model = (u32)((0x80152818u + (u32)(owner) * 952u)));
                if (((!pp_ld_s16((vehicle + 1994 /*Vehicle2056.special*/))) && (((s32)(pp_ld_u8(((0x80153E88u + (u32)(owner) * 8u) + 7 /*Config8.mode*/)))) != 6)))
                    continue;
                (force = (s16)(pp_ld_s16((vehicle + 2016 /*Vehicle2056.force*/))));
                if (((((pp_ld_f32(((model + 8 /*Model952.position*/) + 4 /*Vec3.y*/)) < (-0x1.7c00000000000p+7f)) && (!pp_ld_s8((model + 857 /*Model952.active*/)))) && (!pp_ld_s8((model + 856 /*Model952.clear*/)))) && (((s32)(pp_ld_s16((vehicle + 1732 /*Vehicle2056.phase*/)))) == (-1))))
                    {
                        pp_st_s8((vehicle + 1740 /*Vehicle2056.state*/), ((s8)(1)));
                        pp_call_v(0x800C54F0u, "ii", "func_800C54F0", 2, pp_ai((u32)(pp_ld_s16((vehicle + 1990 /*Vehicle2056.owner*/)))), pp_ai((u32)(0)));
                        return;
                    }
                if ((((pp_ld_s32(0x8014A110u) == 4) || (pp_ld_s32(0x8014A110u) == 5)) || (pp_ld_s32(0x8014A110u) == 6)))
                    continue;
                if (((((((((((pp_ld_u32(0x801174B4u) & ((u32)(4194312)))) && (pp_ld_s32(0x8014A110u) != 1)) && (!pp_ld_s8(0x801403D0u))) && (!pp_ld_s8(0x80152718u))) && (!pp_ld_s8(0x8013FECBu))) && (((s32)(pp_ld_s8((model + 239 /*Model952.marker*/)))) != 1)) && ((s32)pp_call_i(0x800CF604u, "i", "func_800CF604", 1, pp_ai((u32)(pp_ld_s16((vehicle + 1990 /*Vehicle2056.owner*/))))))) && (pp_ld_f32((vehicle + 2028 /*Vehicle2056.update*/)) > pp_ld_f32(0x80124124u))) && (((pp_ld_f32((vehicle + 1008 /*Vehicle2056.speed*/)) < 0x1.9000000000000p+4f) || ((s32)(force))))))
                    {
                        if ((!force))
                            {
                                if ((pp_ld_f32((vehicle + 2008 /*Vehicle2056.timer*/)) == 0x0.0p+0f))
                                    pp_st_f32((vehicle + 2008 /*Vehicle2056.timer*/), pp_ld_f32((vehicle + 1812 /*Vehicle2056.clock*/)));
                                else
                                    {
                                        (input = (u32)((0x8014A118u + (u32)(owner) * 76u)));
                                        (factor = (s32)(1));
                                        if ((pp_ld_u32((input + 44 /*Input76.mask*/)) & pp_ld_u32((input + 8 /*Input76.pressed*/))))
                                            (factor = (s32)(2));
                                        if ((factor == 4))
                                            pp_st_f32((vehicle + 2008 /*Vehicle2056.timer*/), pp_ld_f32((vehicle + 1812 /*Vehicle2056.clock*/)));
                                        else
                                            if (((0x1.8000000000000p+2f * ((f32)(factor))) < (pp_ld_f32((vehicle + 1812 /*Vehicle2056.clock*/)) - pp_ld_f32((vehicle + 2008 /*Vehicle2056.timer*/)))))
                                                (force = (s16)(((s16)(1))));
                                    }
                            }
                        if (force)
                            {
                                pp_call_v(0x800C4F68u, "iii", "func_800C4F68", 3, pp_ai((u32)(2)), pp_ai((u32)(vehicle)), pp_ai((u32)(1)));
                                pp_st_s8((model + 856 /*Model952.clear*/), ((s8)(2)));
                                pp_st_s8((model + 857 /*Model952.active*/), ((s8)((-1))));
                                pp_st_f32((vehicle + 2008 /*Vehicle2056.timer*/), 0x0.0p+0f);
                                pp_st_s8((vehicle + 1740 /*Vehicle2056.state*/), ((s8)(1)));
                            }
                    }
                else
                    pp_st_f32((vehicle + 2008 /*Vehicle2056.timer*/), 0x0.0p+0f);
            }
        for ((player_index = (s16)(((s16)(0)))); (((s32)(player_index)) < ((s32)(pp_ld_s16(0x8014A108u)))); (player_index++))
            {
                (owner = (s16)(((s16)(pp_ld_u8(((0x8014A118u + (u32)(player_index) * 76u) + 0 /*Input76.player*/))))));
                (model = (u32)((0x80152818u + (u32)(owner) * 952u)));
                (vehicle = (u32)((0x8014A250u + (u32)(owner) * 2056u)));
                if ((pp_ld_f32((model + 256 /*Model952.progress*/)) > pp_ld_f32((model + 260 /*Model952.previous*/))))
                    {
                        pp_st_f32((model + 832 /*Model952.start*/), 0x0.0p+0f);
                        pp_st_f32((model + 260 /*Model952.previous*/), pp_ld_f32((model + 256 /*Model952.progress*/)));
                        pp_st_f32((model + 868 /*Model952.angle*/), 0x0.0p+0f);
                        continue;
                    }
                if ((!((s32)pp_call_i(0x800CF604u, "i", "func_800CF604", 1, pp_ai((u32)(pp_ld_s16((vehicle + 1990 /*Vehicle2056.owner*/))))))))
                    {
                        pp_st_f32((model + 832 /*Model952.start*/), 0x0.0p+0f);
                        pp_st_f32((model + 868 /*Model952.angle*/), 0x0.0p+0f);
                        continue;
                    }
                if ((pp_ld_f32((model + 832 /*Model952.start*/)) == 0x0.0p+0f))
                    {
                        pp_st_f32((model + 832 /*Model952.start*/), pp_ld_f32((vehicle + 1812 /*Vehicle2056.clock*/)));
                        continue;
                    }
                if ((!((0x1.0000000000000p+1f < (pp_ld_f32((vehicle + 1812 /*Vehicle2056.clock*/)) - pp_ld_f32((model + 832 /*Model952.start*/)))))))
                    continue;
                pp_st_s32((_fp + 24), ((s32)(pp_ld_s16((model + 250 /*Model952.segment*/)))));
                pp_st_s32((_fp + 28), ((s32)(pp_ld_s16((model + 252 /*Model952.point*/)))));
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < 5); (j++))
                    pp_call_v(0x800B9F60u, "iiii", "func_800B9F60", 4, pp_ai((u32)(pp_ld_s32((_fp + 24)))), pp_ai((u32)(pp_ld_s32((_fp + 28)))), pp_ai((u32)((_fp + 24))), pp_ai((u32)((_fp + 28))));
                if ((pp_ld_s32((_fp + 24)) >= 0))
                    {
                        pp_st_f32(((_fp + 0) + 0 /*Vec3.x*/), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*Route16.children*/)) + (u32)(pp_ld_s32((_fp + 24))) * 16u) + 4 /*Route16.points*/)) + (u32)(pp_ld_s32((_fp + 28))) * 6u) + 0 /*Point6.x*/)))))) - pp_ld_f32(((model + 8 /*Model952.position*/) + 0 /*Vec3.x*/))));
                        pp_st_f32(((_fp + 0) + 4 /*Vec3.y*/), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*Route16.children*/)) + (u32)(pp_ld_s32((_fp + 24))) * 16u) + 4 /*Route16.points*/)) + (u32)(pp_ld_s32((_fp + 28))) * 6u) + 2 /*Point6.y*/)))))) - pp_ld_f32(((model + 8 /*Model952.position*/) + 4 /*Vec3.y*/))));
                        pp_st_f32(((_fp + 0) + 8 /*Vec3.z*/), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((pp_ld_u32((0x801407F0u + 12 /*Route16.children*/)) + (u32)(pp_ld_s32((_fp + 24))) * 16u) + 4 /*Route16.points*/)) + (u32)(pp_ld_s32((_fp + 28))) * 6u) + 4 /*Point6.z*/)))))) - pp_ld_f32(((model + 8 /*Model952.position*/) + 8 /*Vec3.z*/))));
                    }
                else
                    {
                        pp_st_f32(((_fp + 0) + 0 /*Vec3.x*/), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*Route16.points*/)) + (u32)(pp_ld_s32((_fp + 28))) * 6u) + 0 /*Point6.x*/)))))) - pp_ld_f32(((model + 8 /*Model952.position*/) + 0 /*Vec3.x*/))));
                        pp_st_f32(((_fp + 0) + 4 /*Vec3.y*/), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*Route16.points*/)) + (u32)(pp_ld_s32((_fp + 28))) * 6u) + 2 /*Point6.y*/)))))) - pp_ld_f32(((model + 8 /*Model952.position*/) + 4 /*Vec3.y*/))));
                        pp_st_f32(((_fp + 0) + 8 /*Vec3.z*/), (((f32)(((s32)(pp_ld_s16(((pp_ld_u32((0x801407F0u + 4 /*Route16.points*/)) + (u32)(pp_ld_s32((_fp + 28))) * 6u) + 4 /*Point6.z*/)))))) - pp_ld_f32(((model + 8 /*Model952.position*/) + 8 /*Vec3.z*/))));
                    }
                pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_ai((u32)((model + 44 /*Model952.basis*/))));
                pp_st_f32((model + 868 /*Model952.angle*/), pp_call_f(0x8008C768u, "ff", "func_8008C768", 2, pp_af(pp_ld_f32(((_fp + 12) + 0 /*Vec3.x*/))), pp_af(pp_ld_f32(((_fp + 12) + 8 /*Vec3.z*/)))));
            }
    }
}

PPRet pp_thunk_menu_controller_remap(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_menu_controller_remap();
    return r;
}
const PPPortInfo pp_info_menu_controller_remap = { "menu_controller_remap", 0x800CF69Cu, "", 'v', 32, pp_thunk_menu_controller_remap, 'g' };
