/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800E8F10
 *   ROM addr : 0x800E8F10   size: 804 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800E8F10.c (byte-matched; lock src/blob/func_800E8F10.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800E8F10.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800E8F10(s16 update, u32 object, u32 position, u32 matrix);

/* func_800E8F10 @ 0x800E8F10: mechanically ported by port.py */
void pp_func_800E8F10(s16 update, u32 object, u32 position, u32 matrix)
{
    PP_FRAME(_fp, 24);
    {
        s8 slot = (s8)(pp_ld_s8((object + 860 /*.slot*/)));
        s32 next;
        s16 previous;
        s16 track;
        f32 amount;
        f32 length;
        if ((!update))
            {
                pp_st_s16((0x80138668u + (u32)(slot) * 2u), pp_st_s16((0x801391E8u + (u32)(slot) * 2u), ((s16)(pp_f2i_s32(pp_ld_f32((position + (u32)(0) * 4u)))))));
                pp_st_s16((0x80138878u + (u32)(slot) * 2u), pp_ld_s16((object + 828 /*.track*/)));
                pp_st_f32((0x801392B8u + (u32)(slot) * 4u), pp_ld_f32(0x801543CCu));
                pp_st_f32((0x80139308u + (u32)(slot) * 4u), 0x0.0p+0f);
            }
        else
            {
                if ((pp_ld_f32((0x801392B8u + (u32)(slot) * 4u)) > pp_ld_f32(0x801543CCu)))
                    pp_st_f32((0x801392B8u + (u32)(slot) * 4u), 0x0.0p+0f);
                (track = (s16)(pp_ld_s16((0x80138878u + (u32)(slot) * 2u))));
                (amount = (f32)(((((pp_ld_f32(0x801543CCu) - pp_ld_f32((0x801392B8u + (u32)(slot) * 4u)))) * ((0x1.9000000000000p+6f + (((f32)(((((s32)(pp_ld_s16((object + 248 /*.speed*/)))) >> 2)))) * 0x1.7777780000000p+0f)))) - pp_ld_f32((0x80139308u + (u32)(slot) * 4u)))));
                for ((previous = (s16)(pp_ld_s16((0x801391E8u + (u32)(slot) * 2u)))); ; )
                    {
                        (next = (s32)(((s32)(((s16)pp_call_i(0x800B9338u, "ii", "func_800B9338", 2, pp_ai((u32)(previous)), pp_ai((u32)(track))))))));
                        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), ((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(next) * 8u) + 0 /*.x*/)))) - ((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(previous) * 8u) + 0 /*.x*/))))))));
                        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), ((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(next) * 8u) + 2 /*.y*/)))) - ((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(previous) * 8u) + 2 /*.y*/))))))));
                        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), ((f32)((((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(next) * 8u) + 4 /*.z*/)))) - ((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(previous) * 8u) + 4 /*.z*/))))))));
                        (length = (f32)(sqrtf((((pp_ld_f32(((_fp + 12) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u)))))));
                        if ((length <= amount))
                            {
                                ({ u32 _t1 = (0x80139308u + (u32)(slot) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(length))); });
                                (previous = (s16)(((s16)(next))));
                                pp_st_s16((0x801391E8u + (u32)(slot) * 2u), ((s16)(next)));
                                (amount = (f32)((f32)amount - (f32)(length)));
                            }
                        else
                            {
                                pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((((amount / length)) * pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))) + ((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(previous) * 8u) + 0 /*.x*/))))))));
                                pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((((amount / length)) * pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))) + ((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(previous) * 8u) + 2 /*.y*/))))))));
                                pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((((amount / length)) * pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))) + ((f32)(((s32)(pp_ld_s16(((pp_ld_u32(((0x8012E5E8u + (u32)(track) * 8u) + 4 /*.points*/)) + (u32)(previous) * 8u) + 4 /*.z*/))))))));
                                break;
                            }
                    }
                ({ u32 _t2 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(0x1.4000000000000p+3f))); });
                ({ u32 _t3 = ((_fp + 0) + (u32)(0) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) - (f32)(pp_ld_f32((position + (u32)(0) * 4u))))); });
                ({ u32 _t4 = ((_fp + 0) + (u32)(1) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) - (f32)(pp_ld_f32((position + (u32)(1) * 4u))))); });
                ({ u32 _t5 = ((_fp + 0) + (u32)(2) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) - (f32)(pp_ld_f32((position + (u32)(2) * 4u))))); });
                pp_st_f32((0x80152720u + (u32)(slot) * 4u), 0x0.0p+0f);
                pp_call_v(0x800E8D50u, "iiii", "func_800E8D50", 4, pp_ai((u32)(object)), pp_ai((u32)(position)), pp_ai((u32)(matrix)), pp_ai((u32)((_fp + 0))));
            }
    }
}

PPRet pp_thunk_func_800E8F10(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800E8F10((s16)a[0].v.i, (u32)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i);
    return r;
}
const PPPortInfo pp_info_func_800E8F10 = { "func_800E8F10", 0x800E8F10u, "iiii", 'v', 32, pp_thunk_func_800E8F10, 'g' };
