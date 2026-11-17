/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : stats_totals_accumulate
 *   ROM addr : 0x800F769C   size: 1020 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F769C.c (byte-matched; lock src/blob/func_800F769C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/save/stats_totals_accumulate.c (see docs/058). */
#include "pp_rt.h"

void pp_stats_totals_accumulate(u32 object);

/* stats_totals_accumulate @ 0x800F769C: mechanically ported by port.py */
void pp_stats_totals_accumulate(u32 object)
{
    {
        u32 s;
        s32 i;
        s32 j;
        s32 k;
        if (!pp_ld_u32(pp_ld_u32(object + 0 /*Object.model*/) + 44 /*Model.holder*/))
            return;
        s = pp_ld_u32(pp_ld_u32(pp_ld_u32(object + 0 /*Object.model*/) + 44 /*Model.holder*/) + 0 /*Holder.statistics*/);
        for (i = 0; i < 12; i++)
            {
                pp_st_f32(0x80150F88u + (u32)i * 96u + 64 /*StatsA.total*/, pp_ld_f32(0x80150F88u + (u32)i * 96u + 64 /*StatsA.total*/) + pp_ld_f32(s + 140 /*Statistics.a*/ + (u32)i * 96u + 64 /*StatsA.total*/));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 0 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 0 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 0 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 1 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 1 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 1 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 2 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 2 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 2 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 3 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 3 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 3 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 4 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 4 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 4 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 5 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 5 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 5 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 6 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 6 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 6 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 7 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 7 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 7 * 2u)));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 8 * 2u, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 68 /*StatsA.count*/ + 8 * 2u) + pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 68 /*StatsA.count*/ + 8 * 2u)));
                pp_st_u32(0x80150F88u + (u32)i * 96u + 88 /*StatsA.sum*/, pp_ld_u32(0x80150F88u + (u32)i * 96u + 88 /*StatsA.sum*/) + pp_ld_u32(s + 140 /*Statistics.a*/ + (u32)i * 96u + 88 /*StatsA.sum*/));
                pp_st_u16(0x80150F88u + (u32)i * 96u + 92 /*StatsA.flags*/, (u16)(pp_ld_u16(0x80150F88u + (u32)i * 96u + 92 /*StatsA.flags*/) | pp_ld_u16(s + 140 /*Statistics.a*/ + (u32)i * 96u + 92 /*StatsA.flags*/)));
            }
        for (i = 0; i < 4; i++)
            {
                if (pp_ld_u32(0x80151410u + (u32)i * 64u + 4 /*StatsB.max0*/) < pp_ld_u32(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 4 /*StatsB.max0*/))
                    pp_st_u32(0x80151410u + (u32)i * 64u + 4 /*StatsB.max0*/, pp_ld_u32(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 4 /*StatsB.max0*/));
                if (pp_ld_u32(0x80151410u + (u32)i * 64u + 8 /*StatsB.max1*/) < pp_ld_u32(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 8 /*StatsB.max1*/))
                    pp_st_u32(0x80151410u + (u32)i * 64u + 8 /*StatsB.max1*/, pp_ld_u32(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 8 /*StatsB.max1*/));
                pp_st_u32(0x80151410u + (u32)i * 64u + 12 /*StatsB.total*/, pp_ld_u32(0x80151410u + (u32)i * 64u + 12 /*StatsB.total*/) + pp_ld_u32(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 12 /*StatsB.total*/));
                pp_st_u16(0x80151410u + (u32)i * 64u + 16 /*StatsB.count0*/, (u16)(pp_ld_u16(0x80151410u + (u32)i * 64u + 16 /*StatsB.count0*/) + pp_ld_u16(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 16 /*StatsB.count0*/)));
                pp_st_u16(0x80151410u + (u32)i * 64u + 18 /*StatsB.count1*/, (u16)(pp_ld_u16(0x80151410u + (u32)i * 64u + 18 /*StatsB.count1*/) + pp_ld_u16(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 18 /*StatsB.count1*/)));
                for (j = 0; j < 10; j++)
                    pp_st_u32(0x80151410u + (u32)i * 64u + 20 /*StatsB.sum*/ + (u32)j * 4u, pp_ld_u32(0x80151410u + (u32)i * 64u + 20 /*StatsB.sum*/ + (u32)j * 4u) + pp_ld_u32(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 20 /*StatsB.sum*/ + (u32)j * 4u));
                pp_st_u16(0x80151410u + (u32)i * 64u + 60 /*StatsB.flags*/, (u16)(pp_ld_u16(0x80151410u + (u32)i * 64u + 60 /*StatsB.flags*/) | pp_ld_u16(s + 1292 /*Statistics.b*/ + (u32)i * 64u + 60 /*StatsB.flags*/)));
            }
        for (i = 0; i < 8; i++)
            {
                pp_st_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 0 * 2u, (u16)(pp_ld_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 0 * 2u) + pp_ld_u16(s + 1548 /*Statistics.c*/ + (u32)i * 12u + 4 /*StatsC.count*/ + 0 * 2u)));
                pp_st_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 1 * 2u, (u16)(pp_ld_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 1 * 2u) + pp_ld_u16(s + 1548 /*Statistics.c*/ + (u32)i * 12u + 4 /*StatsC.count*/ + 1 * 2u)));
                pp_st_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 2 * 2u, (u16)(pp_ld_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 2 * 2u) + pp_ld_u16(s + 1548 /*Statistics.c*/ + (u32)i * 12u + 4 /*StatsC.count*/ + 2 * 2u)));
                pp_st_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 3 * 2u, (u16)(pp_ld_u16(0x80151578u + (u32)i * 12u + 4 /*StatsC.count*/ + 3 * 2u) + pp_ld_u16(s + 1548 /*Statistics.c*/ + (u32)i * 12u + 4 /*StatsC.count*/ + 3 * 2u)));
            }
        for (i = 0; i != 1; i++)
            {
                if (pp_ld_f32(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 4 /*StatsD.minimum*/) > 0.0f && (pp_ld_f32(0x801515F8u + (u32)i * 24u + 4 /*StatsD.minimum*/) == 0.0f || pp_ld_f32(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 4 /*StatsD.minimum*/) < pp_ld_f32(0x801515F8u + (u32)i * 24u + 4 /*StatsD.minimum*/)))
                    pp_st_f32(0x801515F8u + (u32)i * 24u + 4 /*StatsD.minimum*/, pp_ld_f32(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 4 /*StatsD.minimum*/));
                pp_st_f32(0x801515F8u + (u32)i * 24u + 8 /*StatsD.total*/, pp_ld_f32(0x801515F8u + (u32)i * 24u + 8 /*StatsD.total*/) + pp_ld_f32(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 8 /*StatsD.total*/));
                pp_st_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 0 * 2u, (u16)(pp_ld_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 0 * 2u) + pp_ld_u16(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 12 /*StatsD.count*/ + 0 * 2u)));
                pp_st_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 1 * 2u, (u16)(pp_ld_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 1 * 2u) + pp_ld_u16(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 12 /*StatsD.count*/ + 1 * 2u)));
                pp_st_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 2 * 2u, (u16)(pp_ld_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 2 * 2u) + pp_ld_u16(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 12 /*StatsD.count*/ + 2 * 2u)));
                pp_st_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 3 * 2u, (u16)(pp_ld_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 3 * 2u) + pp_ld_u16(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 12 /*StatsD.count*/ + 3 * 2u)));
                pp_st_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 4 * 2u, (u16)(pp_ld_u16(0x801515F8u + (u32)i * 24u + 12 /*StatsD.count*/ + 4 * 2u) + pp_ld_u16(s + 1644 /*Statistics.d*/ + (u32)i * 24u + 12 /*StatsD.count*/ + 4 * 2u)));
            }
        for (k = 0; k < 4; k++)
            {
                pp_st_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 0 * 2u, (u16)(pp_ld_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 0 * 2u) + pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 4 /*StatsE.count*/ + 0 * 2u)));
                pp_st_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 1 * 2u, (u16)(pp_ld_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 1 * 2u) + pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 4 /*StatsE.count*/ + 1 * 2u)));
                pp_st_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 2 * 2u, (u16)(pp_ld_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 2 * 2u) + pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 4 /*StatsE.count*/ + 2 * 2u)));
                pp_st_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 3 * 2u, (u16)(pp_ld_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 3 * 2u) + pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 4 /*StatsE.count*/ + 3 * 2u)));
                pp_st_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 4 * 2u, (u16)(pp_ld_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 4 * 2u) + pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 4 /*StatsE.count*/ + 4 * 2u)));
                pp_st_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 5 * 2u, (u16)(pp_ld_u16(0x80151618u + (u32)k * 28u + 4 /*StatsE.count*/ + 5 * 2u) + pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 4 /*StatsE.count*/ + 5 * 2u)));
                if (pp_ld_u16(0x80151618u + (u32)k * 28u + 16 /*StatsE.maximum*/) < pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 16 /*StatsE.maximum*/))
                    pp_st_u16(0x80151618u + (u32)k * 28u + 16 /*StatsE.maximum*/, pp_ld_u16(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 16 /*StatsE.maximum*/));
                pp_st_u32(0x80151618u + (u32)k * 28u + 24 /*StatsE.total*/, pp_ld_u32(0x80151618u + (u32)k * 28u + 24 /*StatsE.total*/) + pp_ld_u32(s + 1668 /*Statistics.e*/ + (u32)k * 28u + 24 /*StatsE.total*/));
            }
    }
}

PPRet pp_thunk_stats_totals_accumulate(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_stats_totals_accumulate(a[0].v.i);
    return r;
}
const PPPortInfo pp_info_stats_totals_accumulate = { "stats_totals_accumulate", 0x800F769Cu, "i", 'v', 32, pp_thunk_stats_totals_accumulate, 'g' };
