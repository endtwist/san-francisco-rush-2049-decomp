/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800F769C
 *   ROM addr : 0x800F769C   size: 1020 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/func_800F769C.c (byte-matched; lock src/blob/func_800F769C.c)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800F769C.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800F769C(u32 object);

/* func_800F769C @ 0x800F769C: mechanically ported by port.py */
void pp_func_800F769C(u32 object)
{
    {
        u32 s;
        s32 i;
        s32 j;
        s32 k;
        if ((!pp_ld_u32((pp_ld_u32((object + 0 /*Object.model*/)) + 44 /*Model.holder*/))))
            return;
        (s = (u32)(pp_ld_u32((pp_ld_u32((pp_ld_u32((object + 0 /*Object.model*/)) + 44 /*Model.holder*/)) + 0 /*Holder.statistics*/))));
        for ((i = (s32)(0)); (i < 12); (i++))
            {
                ({ u32 _t1 = ((0x80150F88u + (u32)(i) * 96u) + 64 /*StatsA.total*/); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) + (f32)(pp_ld_f32((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 64 /*StatsA.total*/))))); });
                ({ u32 _t2 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(0) * 2u); pp_st_u16(_t2, (u16)((s32)pp_ld_u16(_t2) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(0) * 2u))))))); });
                ({ u32 _t3 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(1) * 2u); pp_st_u16(_t3, (u16)((s32)pp_ld_u16(_t3) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(1) * 2u))))))); });
                ({ u32 _t4 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(2) * 2u); pp_st_u16(_t4, (u16)((s32)pp_ld_u16(_t4) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(2) * 2u))))))); });
                ({ u32 _t5 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(3) * 2u); pp_st_u16(_t5, (u16)((s32)pp_ld_u16(_t5) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(3) * 2u))))))); });
                ({ u32 _t6 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(4) * 2u); pp_st_u16(_t6, (u16)((s32)pp_ld_u16(_t6) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(4) * 2u))))))); });
                ({ u32 _t7 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(5) * 2u); pp_st_u16(_t7, (u16)((s32)pp_ld_u16(_t7) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(5) * 2u))))))); });
                ({ u32 _t8 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(6) * 2u); pp_st_u16(_t8, (u16)((s32)pp_ld_u16(_t8) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(6) * 2u))))))); });
                ({ u32 _t9 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(7) * 2u); pp_st_u16(_t9, (u16)((s32)pp_ld_u16(_t9) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(7) * 2u))))))); });
                ({ u32 _t10 = (((0x80150F88u + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(8) * 2u); pp_st_u16(_t10, (u16)((s32)pp_ld_u16(_t10) + (s32)(((s32)(pp_ld_u16(((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 68 /*StatsA.count*/) + (u32)(8) * 2u))))))); });
                ({ u32 _t11 = ((0x80150F88u + (u32)(i) * 96u) + 88 /*StatsA.sum*/); pp_st_u32(_t11, (u32)((u32)pp_ld_u32(_t11) + (u32)(pp_ld_u32((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 88 /*StatsA.sum*/))))); });
                ({ u32 _t12 = ((0x80150F88u + (u32)(i) * 96u) + 92 /*StatsA.flags*/); pp_st_u16(_t12, (u16)((s32)pp_ld_u16(_t12) | (s32)(((s32)(pp_ld_u16((((s + 140 /*Statistics.a*/) + (u32)(i) * 96u) + 92 /*StatsA.flags*/))))))); });
            }
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                if ((pp_ld_u32(((0x80151410u + (u32)(i) * 64u) + 4 /*StatsB.max0*/)) < pp_ld_u32((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 4 /*StatsB.max0*/))))
                    pp_st_u32(((0x80151410u + (u32)(i) * 64u) + 4 /*StatsB.max0*/), pp_ld_u32((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 4 /*StatsB.max0*/)));
                if ((pp_ld_u32(((0x80151410u + (u32)(i) * 64u) + 8 /*StatsB.max1*/)) < pp_ld_u32((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 8 /*StatsB.max1*/))))
                    pp_st_u32(((0x80151410u + (u32)(i) * 64u) + 8 /*StatsB.max1*/), pp_ld_u32((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 8 /*StatsB.max1*/)));
                ({ u32 _t13 = ((0x80151410u + (u32)(i) * 64u) + 12 /*StatsB.total*/); pp_st_u32(_t13, (u32)((u32)pp_ld_u32(_t13) + (u32)(pp_ld_u32((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 12 /*StatsB.total*/))))); });
                ({ u32 _t14 = ((0x80151410u + (u32)(i) * 64u) + 16 /*StatsB.count0*/); pp_st_u16(_t14, (u16)((s32)pp_ld_u16(_t14) + (s32)(((s32)(pp_ld_u16((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 16 /*StatsB.count0*/))))))); });
                ({ u32 _t15 = ((0x80151410u + (u32)(i) * 64u) + 18 /*StatsB.count1*/); pp_st_u16(_t15, (u16)((s32)pp_ld_u16(_t15) + (s32)(((s32)(pp_ld_u16((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 18 /*StatsB.count1*/))))))); });
                for ((j = (s32)(0)); (j < 10); (j++))
                    ({ u32 _t16 = (((0x80151410u + (u32)(i) * 64u) + 20 /*StatsB.sum*/) + (u32)(j) * 4u); pp_st_u32(_t16, (u32)((u32)pp_ld_u32(_t16) + (u32)(pp_ld_u32(((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 20 /*StatsB.sum*/) + (u32)(j) * 4u))))); });
                ({ u32 _t17 = ((0x80151410u + (u32)(i) * 64u) + 60 /*StatsB.flags*/); pp_st_u16(_t17, (u16)((s32)pp_ld_u16(_t17) | (s32)(((s32)(pp_ld_u16((((s + 1292 /*Statistics.b*/) + (u32)(i) * 64u) + 60 /*StatsB.flags*/))))))); });
            }
        for ((i = (s32)(0)); (i < 8); (i++))
            {
                ({ u32 _t18 = (((0x80151578u + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(0) * 2u); pp_st_u16(_t18, (u16)((s32)pp_ld_u16(_t18) + (s32)(((s32)(pp_ld_u16(((((s + 1548 /*Statistics.c*/) + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(0) * 2u))))))); });
                ({ u32 _t19 = (((0x80151578u + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(1) * 2u); pp_st_u16(_t19, (u16)((s32)pp_ld_u16(_t19) + (s32)(((s32)(pp_ld_u16(((((s + 1548 /*Statistics.c*/) + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(1) * 2u))))))); });
                ({ u32 _t20 = (((0x80151578u + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(2) * 2u); pp_st_u16(_t20, (u16)((s32)pp_ld_u16(_t20) + (s32)(((s32)(pp_ld_u16(((((s + 1548 /*Statistics.c*/) + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(2) * 2u))))))); });
                ({ u32 _t21 = (((0x80151578u + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(3) * 2u); pp_st_u16(_t21, (u16)((s32)pp_ld_u16(_t21) + (s32)(((s32)(pp_ld_u16(((((s + 1548 /*Statistics.c*/) + (u32)(i) * 12u) + 4 /*StatsC.count*/) + (u32)(3) * 2u))))))); });
            }
        for ((i = (s32)(0)); (i != 1); (i++))
            {
                if (((pp_ld_f32((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 4 /*StatsD.minimum*/)) > 0x0.0p+0f) && (((pp_ld_f32(((0x801515F8u + (u32)(i) * 24u) + 4 /*StatsD.minimum*/)) == 0x0.0p+0f) || (pp_ld_f32((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 4 /*StatsD.minimum*/)) < pp_ld_f32(((0x801515F8u + (u32)(i) * 24u) + 4 /*StatsD.minimum*/)))))))
                    pp_st_f32(((0x801515F8u + (u32)(i) * 24u) + 4 /*StatsD.minimum*/), pp_ld_f32((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 4 /*StatsD.minimum*/)));
                ({ u32 _t22 = ((0x801515F8u + (u32)(i) * 24u) + 8 /*StatsD.total*/); pp_st_f32(_t22, (f32)((f32)pp_ld_f32(_t22) + (f32)(pp_ld_f32((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 8 /*StatsD.total*/))))); });
                ({ u32 _t23 = (((0x801515F8u + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(0) * 2u); pp_st_u16(_t23, (u16)((s32)pp_ld_u16(_t23) + (s32)(((s32)(pp_ld_u16(((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(0) * 2u))))))); });
                ({ u32 _t24 = (((0x801515F8u + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(1) * 2u); pp_st_u16(_t24, (u16)((s32)pp_ld_u16(_t24) + (s32)(((s32)(pp_ld_u16(((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(1) * 2u))))))); });
                ({ u32 _t25 = (((0x801515F8u + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(2) * 2u); pp_st_u16(_t25, (u16)((s32)pp_ld_u16(_t25) + (s32)(((s32)(pp_ld_u16(((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(2) * 2u))))))); });
                ({ u32 _t26 = (((0x801515F8u + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(3) * 2u); pp_st_u16(_t26, (u16)((s32)pp_ld_u16(_t26) + (s32)(((s32)(pp_ld_u16(((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(3) * 2u))))))); });
                ({ u32 _t27 = (((0x801515F8u + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(4) * 2u); pp_st_u16(_t27, (u16)((s32)pp_ld_u16(_t27) + (s32)(((s32)(pp_ld_u16(((((s + 1644 /*Statistics.d*/) + (u32)(i) * 24u) + 12 /*StatsD.count*/) + (u32)(4) * 2u))))))); });
            }
        for ((k = (s32)(0)); (k < 4); (k++))
            {
                ({ u32 _t28 = (((0x80151618u + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(0) * 2u); pp_st_u16(_t28, (u16)((s32)pp_ld_u16(_t28) + (s32)(((s32)(pp_ld_u16(((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(0) * 2u))))))); });
                ({ u32 _t29 = (((0x80151618u + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(1) * 2u); pp_st_u16(_t29, (u16)((s32)pp_ld_u16(_t29) + (s32)(((s32)(pp_ld_u16(((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(1) * 2u))))))); });
                ({ u32 _t30 = (((0x80151618u + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(2) * 2u); pp_st_u16(_t30, (u16)((s32)pp_ld_u16(_t30) + (s32)(((s32)(pp_ld_u16(((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(2) * 2u))))))); });
                ({ u32 _t31 = (((0x80151618u + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(3) * 2u); pp_st_u16(_t31, (u16)((s32)pp_ld_u16(_t31) + (s32)(((s32)(pp_ld_u16(((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(3) * 2u))))))); });
                ({ u32 _t32 = (((0x80151618u + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(4) * 2u); pp_st_u16(_t32, (u16)((s32)pp_ld_u16(_t32) + (s32)(((s32)(pp_ld_u16(((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(4) * 2u))))))); });
                ({ u32 _t33 = (((0x80151618u + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(5) * 2u); pp_st_u16(_t33, (u16)((s32)pp_ld_u16(_t33) + (s32)(((s32)(pp_ld_u16(((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 4 /*StatsE.count*/) + (u32)(5) * 2u))))))); });
                if ((((s32)(pp_ld_u16(((0x80151618u + (u32)(k) * 28u) + 16 /*StatsE.maximum*/)))) < ((s32)(pp_ld_u16((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 16 /*StatsE.maximum*/))))))
                    pp_st_u16(((0x80151618u + (u32)(k) * 28u) + 16 /*StatsE.maximum*/), pp_ld_u16((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 16 /*StatsE.maximum*/)));
                ({ u32 _t34 = ((0x80151618u + (u32)(k) * 28u) + 24 /*StatsE.total*/); pp_st_u32(_t34, (u32)((u32)pp_ld_u32(_t34) + (u32)(pp_ld_u32((((s + 1668 /*Statistics.e*/) + (u32)(k) * 28u) + 24 /*StatsE.total*/))))); });
            }
    }
}

PPRet pp_thunk_func_800F769C(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800F769C((u32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_800F769C = { "func_800F769C", 0x800F769Cu, "i", 'v', 32, pp_thunk_func_800F769C, 'g' };
