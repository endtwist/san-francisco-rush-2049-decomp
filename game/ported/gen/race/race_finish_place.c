/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : race_finish_place
 *   ROM addr : 0x800D1CE0   size: 884 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_car_checkpoints/car_setup_confirm.c (byte-matched; lock src/blob/groups/frontier_car_checkpoints/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/race_finish_place.c (see docs/058). */
#include "pp_rt.h"

void pp_race_finish_place(s32 slot, f32 score);

/* race_finish_place @ 0x800D1CE0: mechanically ported by port.py */
void pp_race_finish_place(s32 slot, f32 score)
{
    PP_FRAME(_fp, 40);
    {
        s16 i;
        s16 j;
        s16 index;
        s16 temp;
        s16 num_locked;
        s16 num_humans_locked;
        f32 ftemp;
        pp_st_s8(((0x80152818u + (u32)(slot) * 952u) + 239 /*.place_locked*/), ((s8)(1)));
        pp_st_f32(((0x80152818u + (u32)(slot) * 952u) + 240 /*.score*/), score);
        (num_humans_locked = (s16)(((s16)(0))));
        for (((i = (s16)(((s16)(0)))), (num_locked = (s16)(((s16)((-1)))))); (((s32)(i)) < ((s32)(pp_ld_s8(0x80152744u)))); (i++))
            {
                (index = (s16)(pp_ld_s16(((0x8014A250u + (u32)(i) * 2056u) + 1990 /*.slot*/))));
                if ((((s32)(pp_ld_s8(((0x80152818u + (u32)(index) * 952u) + 239 /*.place_locked*/)))) == 1))
                    {
                        pp_st_s16(((_fp + 0) + (u32)((++num_locked)) * 2u), index);
                        pp_st_f32(((_fp + 16) + (u32)(num_locked) * 4u), pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 240 /*.score*/)));
                        if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(index) * 2056u) + 1996 /*.drone_type*/)))) == 2))
                            {
                                if (((pp_ld_s32(0x8014A110u) != 2) || (0x8014A250u == (0x8014A250u + (u32)(index) * 2056u))))
                                    {
                                        (num_humans_locked++);
                                    }
                            }
                        if (((((s32)(pp_ld_s8(((0x80152818u + (u32)(index) * 952u) + 857 /*.unk359*/)))) > 0) && (((s32)(pp_ld_s8(((0x8014A250u + (u32)(index) * 2056u) + 2024 /*.unk7E8*/)))) < ((s32)(pp_ld_s16(0x80152734u))))))
                            {
                                pp_st_f32(((_fp + 16) + (u32)(num_locked) * 4u), ((0x1.76fffc0000000p+12f + ((f32)(pp_f2i_s32(((0x1.2000000000000p+3f * pp_ld_f32(0x801543ACu))))))) - pp_ld_f32(((0x80152818u + (u32)(index) * 952u) + 256 /*.distance*/))));
                            }
                    }
            }
        if ((((s32)(pp_ld_s8(((0x8014A250u + (u32)(slot) * 2056u) + 1996 /*.drone_type*/)))) == 2))
            {
                if (((((((s32)(num_humans_locked)) == ((s32)(pp_ld_s16(0x8014A108u)))) || (((pp_ld_s32(0x8014A110u) == 2) && (((s32)(num_humans_locked)) == 1))))) && (((s32)(pp_ld_s8(0x80152718u))) == 0)))
                    {
                        pp_st_s8(0x80152718u, ((s8)(1)));
                        pp_call_v(0x8000153Cu, "f", "viAddTicks", 1, pp_af((0x1.0000000000000p+0f - pp_call_f(0x80001578u, "", "viGetTimeToDeadline", 0))));
                    }
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < ((s32)(num_locked))); (i++))
            {
                for ((j = (s16)(((s16)(0)))); (((s32)(j)) < (((s32)(num_locked)) - ((s32)(i)))); (j++))
                    {
                        if ((pp_ld_f32(((_fp + 16) + (u32)(j) * 4u)) > pp_ld_f32(((_fp + 16) + (u32)((((s32)(j)) + 1)) * 4u))))
                            {
                                (ftemp = (f32)(pp_ld_f32(((_fp + 16) + (u32)(j) * 4u))));
                                pp_st_f32(((_fp + 16) + (u32)(j) * 4u), pp_ld_f32(((_fp + 16) + (u32)((((s32)(j)) + 1)) * 4u)));
                                pp_st_f32(((_fp + 16) + (u32)((((s32)(j)) + 1)) * 4u), ftemp);
                                (temp = (s16)(pp_ld_s16(((_fp + 0) + (u32)(j) * 2u))));
                                pp_st_s16(((_fp + 0) + (u32)(j) * 2u), pp_ld_s16(((_fp + 0) + (u32)((((s32)(j)) + 1)) * 2u)));
                                pp_st_s16(((_fp + 0) + (u32)((((s32)(j)) + 1)) * 2u), temp);
                            }
                    }
            }
        for ((i = (s16)(((s16)(0)))); (((s32)(i)) < (((s32)(num_locked)) + 1)); (i++))
            {
                if (((((s32)(pp_ld_s8(((0x80152818u + (u32)(pp_ld_s16(((_fp + 0) + (u32)(i) * 2u))) * 952u) + 857 /*.unk359*/)))) > 0) && (((s32)(pp_ld_s8(((0x8014A250u + (u32)(pp_ld_s16(((_fp + 0) + (u32)(i) * 2u))) * 2056u) + 2024 /*.unk7E8*/)))) < ((s32)(pp_ld_s16(0x80152734u))))))
                    {
                        pp_st_s8(((0x80152818u + (u32)(pp_ld_s16(((_fp + 0) + (u32)(i) * 2u))) * 952u) + 238 /*.place*/), ((s8)((((((s32)(pp_ld_s16(0x801543CAu))) - ((s32)(num_locked))) + ((s32)(i))) - 1))));
                    }
                else
                    {
                        pp_st_s8(((0x80152818u + (u32)(pp_ld_s16(((_fp + 0) + (u32)(i) * 2u))) * 952u) + 238 /*.place*/), ((s8)(i)));
                    }
            }
        pp_call_v(0x800D1AB0u, "", "func_800D1AB0", 0);
    }
}

PPRet pp_thunk_race_finish_place(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_race_finish_place((s32)a[0].v.i, (f32)a[1].v.f);
    return r;
}
const PPPortInfo pp_info_race_finish_place = { "race_finish_place", 0x800D1CE0u, "if", 'v', 32, pp_thunk_race_finish_place, 'g' };
