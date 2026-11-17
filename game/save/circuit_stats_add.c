/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : circuit_stats_add
 *   ROM addr : 0x800F43B8   size: 576 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F43B8.c (byte-matched; lock src/blob/func_800F43B8.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/circuit_stats_add.c (see docs/058). */
#include "pp_rt.h"

void pp_circuit_stats_add(void);

/* circuit_stats_add @ 0x800F43B8: mechanically ported by port.py */
void pp_circuit_stats_add(void)
{
    {
        s32 i;
        s32 idx;
        u32 rec;
        if (pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/) == 0)
            {
                pp_st_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/, 0x80146150u + pp_ld_u8(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 1 /*.index*/) * 4u);
            }
        idx = pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/)) + 44 /*.data*/) + 0 /*.base*/) + 1788 /*.unk6FC*/);
        for (i = 0; i < 2; i++)
            {
                if (i == 0)
                    {
                        rec = pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/)) + 44 /*.data*/) + 0 /*.base*/) + 1668 /*.recs*/ + (u32)idx * 28u;
                    }
                else
                    {
                        rec = 0x80151618u + (u32)idx * 28u;
                    }
                pp_st_u16(rec + 4 /*.total*/, (u16)(pp_ld_u16(rec + 4 /*.total*/) + 1));
                if (pp_ld_u8(0x80154450u + 1 /*.unk1*/) == 0)
                    {
                        pp_st_u16(rec + 6 /*.count*/ + 0 * 2u, (u16)(pp_ld_u16(rec + 6 /*.count*/ + 0 * 2u) + 1));
                    }
                else
                    if (pp_ld_u8(0x80154450u + 1 /*.unk1*/) == 1)
                        {
                            pp_st_u16(rec + 6 /*.count*/ + 1 * 2u, (u16)(pp_ld_u16(rec + 6 /*.count*/ + 1 * 2u) + 1));
                        }
                    else
                        if (pp_ld_u8(0x80154450u + 1 /*.unk1*/) == 2)
                            {
                                pp_st_u16(rec + 6 /*.count*/ + 2 * 2u, (u16)(pp_ld_u16(rec + 6 /*.count*/ + 2 * 2u) + 1));
                            }
                if (pp_ld_s8(0x80142760u))
                    {
                        pp_st_u16(rec + 12 /*.unkC*/, (u16)(pp_ld_u16(rec + 12 /*.unkC*/) + 1));
                        if (pp_ld_u8(0x80154450u + 1 /*.unk1*/) < 3)
                            {
                                pp_st_u16(rec + 14 /*.unkE*/, (u16)(pp_ld_u16(rec + 14 /*.unkE*/) + 1));
                            }
                    }
                pp_st_s32(rec + 24 /*.sum*/, pp_ld_s32(rec + 24 /*.sum*/) + pp_ld_u16(0x80154450u + 2 /*.unk2*/));
                if (pp_ld_u16(rec + 16 /*.best*/) < pp_ld_u16(0x80154450u + 2 /*.unk2*/))
                    {
                        pp_st_u16(rec + 16 /*.best*/, pp_ld_u16(0x80154450u + 2 /*.unk2*/));
                    }
                if (pp_ld_f32(rec + 20 /*.bestTime*/) == 0.0f || pp_ld_f32(pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/)) + 44 /*.data*/) + 0 /*.base*/) + 1796 /*.unk704*/) < pp_ld_f32(rec + 20 /*.bestTime*/))
                    {
                        pp_st_f32(rec + 20 /*.bestTime*/, pp_ld_f32(pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/)) + 44 /*.data*/) + 0 /*.base*/) + 1796 /*.unk704*/));
                    }
            }
        pp_call_v(0x800CD6E0u, "ii", "profile_circuit_commit", 2, pp_ai(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/)), pp_ai((u8)pp_ld_s8(pp_ld_u32(pp_ld_u32(pp_ld_u32(pp_ld_u32(0x8014A118u + pp_ld_u8(0x801543D4u) * 76u + 72 /*.ref*/)) + 44 /*.data*/) + 0 /*.base*/) + 1788 /*.unk6FC*/)));
    }
}

PPRet pp_thunk_circuit_stats_add(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_circuit_stats_add();
    return r;
}
const PPPortInfo pp_info_circuit_stats_add = { "circuit_stats_add", 0x800F43B8u, "", 'v', 32, pp_thunk_circuit_stats_add, 'g' };
