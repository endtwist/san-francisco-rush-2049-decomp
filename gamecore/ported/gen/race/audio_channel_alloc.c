/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : audio_channel_alloc
 *   ROM addr : 0x800BA00C   size: 676 bytes   image: game (0x80086A50)
 *   subsystem: race
 *   source   : SFRush2049-decomp/src/blob/audio_channel_alloc.c (byte-matched; lock src/blob/audio_channel_alloc.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/audio_channel_alloc.c (see docs/058). */
#include "pp_rt.h"

f32 pp_audio_channel_alloc(s32 from, s32 to);

/* audio_channel_alloc @ 0x800BA00C: mechanically ported by port.py */
f32 pp_audio_channel_alloc(s32 from, s32 to)
{
    PP_FRAME(_fp, 16);
    {
        s32 i;
        s32 end;
        f32 dist;
        if (((to < from) && (to < ((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*.unk2*/))) * 80u) + 46 /*.unk2E*/)))))))
            {
                return (-0x1.0000000000000p+0f);
            }
        if ((to < from))
            {
                (end = (s32)(((s32)(pp_ld_u16((0x801407F0u + 0 /*.count*/))))));
            }
        else
            {
                (end = (s32)(to));
            }
        (dist = (f32)(0x0.0p+0f));
        for ((i = (s32)(from)); (i < end); (i++))
            {
                pp_call_v(0x800B9F60u, "iiii", "func_800B9F60", 4, pp_ai((u32)((-1))), pp_ai((u32)(i)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 0))));
                pp_st_f32(((_fp + 4) + (u32)(0) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.pos*/) + (u32)(0) * 2u))))))));
                pp_st_f32(((_fp + 4) + (u32)(1) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.pos*/) + (u32)(1) * 2u))))))));
                pp_st_f32(((_fp + 4) + (u32)(2) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.pos*/) + (u32)(2) * 2u))))))));
                pp_st_f32(((_fp + 4) + (u32)(1) * 4u), 0x0.0p+0f);
                (dist = (f32)((f32)dist + (f32)(sqrtf((((pp_ld_f32(((_fp + 4) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 4) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 4) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 4) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp + 4) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 4) + (u32)(2) * 4u))))))));
            }
        if ((end != to))
            {
                for ((i = (s32)(((s32)(pp_ld_s16(((0x80151CE8u + (u32)(pp_ld_s16(((0x80151CE8u + (u32)(0) * 80u) + 2 /*.unk2*/))) * 80u) + 46 /*.unk2E*/)))))); (i < to); (i++))
                    {
                        pp_call_v(0x800B9F60u, "iiii", "func_800B9F60", 4, pp_ai((u32)((-1))), pp_ai((u32)(i)), pp_ai((u32)(((u32)(0)))), pp_ai((u32)((_fp + 0))));
                        pp_st_f32(((_fp + 4) + (u32)(0) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*.pos*/) + (u32)(0) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.pos*/) + (u32)(0) * 2u))))))));
                        pp_st_f32(((_fp + 4) + (u32)(1) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*.pos*/) + (u32)(1) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.pos*/) + (u32)(1) * 2u))))))));
                        pp_st_f32(((_fp + 4) + (u32)(2) * 4u), ((f32)((((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(pp_ld_s32((_fp + 0))) * 6u) + 0 /*.pos*/) + (u32)(2) * 2u)))) - ((s32)(pp_ld_s16((((pp_ld_u32((0x801407F0u + 4 /*.points*/)) + (u32)(i) * 6u) + 0 /*.pos*/) + (u32)(2) * 2u))))))));
                        pp_st_f32(((_fp + 4) + (u32)(1) * 4u), 0x0.0p+0f);
                        (dist = (f32)((f32)dist + (f32)(sqrtf((((pp_ld_f32(((_fp + 4) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 4) + (u32)(0) * 4u))) + (pp_ld_f32(((_fp + 4) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 4) + (u32)(1) * 4u)))) + (pp_ld_f32(((_fp + 4) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 4) + (u32)(2) * 4u))))))));
                    }
            }
        return dist;
    }
}

PPRet pp_thunk_audio_channel_alloc(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    r.f = pp_audio_channel_alloc((s32)a[0].v.i, (s32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_audio_channel_alloc = { "audio_channel_alloc", 0x800BA00Cu, "ii", 'f', 32, pp_thunk_audio_channel_alloc, 'g' };
