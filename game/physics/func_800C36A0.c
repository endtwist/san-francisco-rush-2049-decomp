/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : func_800C36A0
 *   ROM addr : 0x800C36A0   size: 1072 bytes   image: game (0x80086A50)
 *   subsystem: unknown
 *   source   : SFRush2049-decomp/src/blob/groups/func_800AD4C8/group.c (byte-matched; lock src/blob/groups/func_800AD4C8/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/func_800C36A0.c (see docs/058). */
#include "pp_rt.h"

void pp_func_800C36A0(u32 car, u32 col);

/* func_800C36A0 @ 0x800C36A0: mechanically ported by port.py */
void pp_func_800C36A0(u32 car, u32 col)
{
    PP_FRAME(_fp, 24);
    {
        s32 i;
        f32 f12;
        f32 k;
        s32 idx;
        u32 poly;
        (k = (f32)(pp_ld_f32((col + 44 /*CCol.k*/))));
        (poly = (u32)(pp_ld_u32((col + 0 /*CCol.poly*/))));
        (idx = (s32)(((s32)(pp_ld_s8((0x801174C4u + (u32)(pp_ld_s16((col + 40 /*CCol.idx*/))) * 1u))))));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (k * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(3) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (k * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(4) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(5) * 4u)) * k));
        pp_st_f32(((car + 556 /*CCar.f556*/) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((car + 556 /*CCar.f556*/) + (u32)(0) * 4u))));
        pp_st_f32(((car + 556 /*CCar.f556*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((car + 556 /*CCar.f556*/) + (u32)(1) * 4u))));
        pp_st_f32(((car + 556 /*CCar.f556*/) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((car + 556 /*CCar.f556*/) + (u32)(2) * 4u))));
        pp_st_f32(((car + 1940 /*CCar.f1940*/) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((car + 1940 /*CCar.f1940*/) + (u32)(0) * 4u))));
        pp_st_f32(((car + 1940 /*CCar.f1940*/) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((car + 1940 /*CCar.f1940*/) + (u32)(1) * 4u))));
        pp_st_f32(((car + 1940 /*CCar.f1940*/) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((car + 1940 /*CCar.f1940*/) + (u32)(2) * 4u))));
        for ((i = (s32)(0)); (i < 4); (i++))
            {
                pp_st_f32((((car + 628 /*CCar.B628*/) + (u32)(i) * 12u) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32((((car + 628 /*CCar.B628*/) + (u32)(i) * 12u) + (u32)(0) * 4u))));
                pp_st_f32((((car + 628 /*CCar.B628*/) + (u32)(i) * 12u) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32((((car + 628 /*CCar.B628*/) + (u32)(i) * 12u) + (u32)(1) * 4u))));
                pp_st_f32((((car + 628 /*CCar.B628*/) + (u32)(i) * 12u) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32((((car + 628 /*CCar.B628*/) + (u32)(i) * 12u) + (u32)(2) * 4u))));
                pp_st_f32((((car + 580 /*CCar.B580*/) + (u32)(i) * 12u) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32((((car + 580 /*CCar.B580*/) + (u32)(i) * 12u) + (u32)(0) * 4u))));
                pp_st_f32((((car + 580 /*CCar.B580*/) + (u32)(i) * 12u) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32((((car + 580 /*CCar.B580*/) + (u32)(i) * 12u) + (u32)(1) * 4u))));
                pp_st_f32((((car + 580 /*CCar.B580*/) + (u32)(i) * 12u) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32((((car + 580 /*CCar.B580*/) + (u32)(i) * 12u) + (u32)(2) * 4u))));
            }
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), ((pp_ld_f32((((car + 244 /*CCar.A244*/) + (u32)(idx) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((car + 76 /*CCar.v76*/) + (u32)(2) * 4u))) - (pp_ld_f32((((car + 244 /*CCar.A244*/) + (u32)(idx) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((car + 76 /*CCar.v76*/) + (u32)(1) * 4u)))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), ((pp_ld_f32((((car + 244 /*CCar.A244*/) + (u32)(idx) * 12u) + (u32)(2) * 4u)) * pp_ld_f32(((car + 76 /*CCar.v76*/) + (u32)(0) * 4u))) - (pp_ld_f32((((car + 244 /*CCar.A244*/) + (u32)(idx) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((car + 76 /*CCar.v76*/) + (u32)(2) * 4u)))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), ((pp_ld_f32((((car + 244 /*CCar.A244*/) + (u32)(idx) * 12u) + (u32)(0) * 4u)) * pp_ld_f32(((car + 76 /*CCar.v76*/) + (u32)(1) * 4u))) - (pp_ld_f32((((car + 244 /*CCar.A244*/) + (u32)(idx) * 12u) + (u32)(1) * 4u)) * pp_ld_f32(((car + 76 /*CCar.v76*/) + (u32)(0) * 4u)))));
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(0) * 4u)) + pp_ld_f32(((car + 64 /*CCar.v64*/) + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(1) * 4u)) + pp_ld_f32(((car + 64 /*CCar.v64*/) + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32(((_fp + 0) + (u32)(2) * 4u)) + pp_ld_f32(((car + 64 /*CCar.v64*/) + (u32)(2) * 4u))));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((car + 748 /*CCar.mat*/))))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((col + 4 /*CCol.m*/))))));
        ({ u32 _t1 = (car + 2004 /*CCar.flags2004*/); pp_st_u32(_t1, (u32)((u32)pp_ld_u32(_t1) | (u32)(((u32)(1048576))))); });
        (i = (s32)((((s32)(pp_ld_u16((poly + 0 /*CPoly.type*/)))) & 15)));
        (f12 = (f32)((pp_ld_f32(0x80123F54u) / pp_ld_f32((car + 1472 /*CCar.f1472*/)))));
        if ((((i == 5) || ((((s32)(pp_ld_u16((poly + 0 /*CPoly.type*/)))) & 8192))) || (i == 6)))
            {
                (k = (f32)(((pp_ld_f32((car + 1592 /*CCar.f1592*/)) * f12) * pp_ld_f32(0x80123F58u))));
            }
        else
            {
                (k = (f32)(((pp_ld_f32((car + 1592 /*CCar.f1592*/)) * f12) * pp_ld_f32(0x80123F5Cu))));
            }
        pp_st_f32(((_fp + 12) + (u32)(0) * 4u), ((-pp_ld_f32(((_fp + 0) + (u32)(0) * 4u))) * k));
        pp_st_f32(((_fp + 12) + (u32)(2) * 4u), ((-pp_ld_f32(((_fp + 0) + (u32)(2) * 4u))) * k));
        if ((((s32)(pp_ld_s8((car + 1996 /*CCar.b1996*/)))) == 1))
            {
                (k = (f32)(((fabsf(((((pp_ld_f32(((car + 748 /*CCar.mat*/) + (u32)(6) * 4u)) * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(3) * 4u))) + (pp_ld_f32(((car + 748 /*CCar.mat*/) + (u32)(7) * 4u)) * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(4) * 4u))))) + (pp_ld_f32(((car + 748 /*CCar.mat*/) + (u32)(8) * 4u)) * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(5) * 4u))))) * pp_ld_f32(0x80123F60u)) + pp_ld_f32(0x80123F64u))));
            }
        else
            {
                (k = (f32)(((fabsf(((((pp_ld_f32(((car + 748 /*CCar.mat*/) + (u32)(6) * 4u)) * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(3) * 4u))) + (pp_ld_f32(((car + 748 /*CCar.mat*/) + (u32)(7) * 4u)) * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(4) * 4u))))) + (pp_ld_f32(((car + 748 /*CCar.mat*/) + (u32)(8) * 4u)) * pp_ld_f32(((col + 4 /*CCol.m*/) + (u32)(5) * 4u))))) * pp_ld_f32(0x80123F68u)) + pp_ld_f32(0x80123F6Cu))));
            }
        pp_st_f32(((_fp + 12) + (u32)(1) * 4u), ((((-pp_ld_f32(((_fp + 0) + (u32)(1) * 4u))) * f12) * pp_ld_f32((car + 1592 /*CCar.f1592*/))) * k));
        pp_call_v(0x8009E820u, "iii", "func_8009E820", 3, pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((col + 4 /*CCol.m*/))))));
        pp_call_v(0x800A61B0u, "iii", "func_800A61B0", 3, pp_ai((u32)(((u32)((_fp + 0))))), pp_ai((u32)(((u32)((_fp + 12))))), pp_ai((u32)(((u32)((car + 748 /*CCar.mat*/))))));
        if (((((((i == 5) || (i == 6))) && (pp_ld_s32(((car + 1548 /*CCar.w1548*/) + (u32)(idx) * 4u)) == 8)) && (fabsf(pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))) < 0x1.f400000000000p+11f)) && (fabsf(pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))) < 0x1.f400000000000p+11f)))
            {
                ({ u32 _t2 = (car + 300 /*CCar.f300*/); pp_st_f32(_t2, (f32)((f32)pp_ld_f32(_t2) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))))); });
                ({ u32 _t3 = (((car + 196 /*CCar.A196*/) + (u32)(idx) * 12u) + (u32)(0) * 4u); pp_st_f32(_t3, (f32)((f32)pp_ld_f32(_t3) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))); });
            }
        else
            {
                ({ u32 _t4 = (((car + 196 /*CCar.A196*/) + (u32)(idx) * 12u) + (u32)(0) * 4u); pp_st_f32(_t4, (f32)((f32)pp_ld_f32(_t4) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(0) * 4u))))); });
                ({ u32 _t5 = (((car + 196 /*CCar.A196*/) + (u32)(idx) * 12u) + (u32)(1) * 4u); pp_st_f32(_t5, (f32)((f32)pp_ld_f32(_t5) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(1) * 4u))))); });
                ({ u32 _t6 = (((car + 196 /*CCar.A196*/) + (u32)(idx) * 12u) + (u32)(2) * 4u); pp_st_f32(_t6, (f32)((f32)pp_ld_f32(_t6) + (f32)(pp_ld_f32(((_fp + 12) + (u32)(2) * 4u))))); });
            }
    }
}

PPRet pp_thunk_func_800C36A0(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_func_800C36A0((u32)a[0].v.i, (u32)a[1].v.i);
    return r;
}
const PPPortInfo pp_info_func_800C36A0 = { "func_800C36A0", 0x800C36A0u, "ii", 'v', 32, pp_thunk_func_800C36A0, 'g' };
