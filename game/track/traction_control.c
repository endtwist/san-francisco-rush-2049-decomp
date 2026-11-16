/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : traction_control
 *   ROM addr : 0x800ACC18   size: 992 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steering_sensitivity/group.c (byte-matched; lock src/blob/groups/frontier_steering_sensitivity/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in gamecore/ported/overrides/traction_control.c (see docs/058). */
#include "pp_rt.h"

static void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out);
static void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2);
void pp_traction_control(s32 arg0, u16 idx, u32 pos, u32 outPos, u32 outMat);

static /* vector_diff_process @ 0x800ACB74: mechanically ported by port.py */
void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_f32(((_fp + 0) + (u32)(0) * 4u), (pp_ld_f32((position + (u32)(0) * 4u)) - pp_ld_f32((origin + (u32)(0) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(1) * 4u), (pp_ld_f32((position + (u32)(1) * 4u)) - pp_ld_f32((origin + (u32)(1) * 4u))));
        pp_st_f32(((_fp + 0) + (u32)(2) * 4u), (pp_ld_f32((position + (u32)(2) * 4u)) - pp_ld_f32((origin + (u32)(2) * 4u))));
        pp_func_800A61B0((_fp + 0), out, basis);
    }
}

static /* func_800A61B0 @ 0x800A61B0: mechanically ported by port.py */
void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32((arg1 + (u32)(0) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(0) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(1) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(2) * 4u)))));
        pp_st_f32((arg1 + (u32)(1) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(3) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(4) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(5) * 4u)))));
        pp_st_f32((arg1 + (u32)(2) * 4u), ((((pp_ld_f32((arg0 + (u32)(0) * 4u)) * pp_ld_f32((arg2 + (u32)(6) * 4u))) + (pp_ld_f32((arg0 + (u32)(1) * 4u)) * pp_ld_f32((arg2 + (u32)(7) * 4u))))) + (pp_ld_f32((arg0 + (u32)(2) * 4u)) * pp_ld_f32((arg2 + (u32)(8) * 4u)))));
    }
}

/* traction_control @ 0x800ACC18: mechanically ported by port.py */
void pp_traction_control(s32 arg0, u16 idx, u32 pos, u32 outPos, u32 outMat)
{
    PP_FRAME(_fp, 112);
    {
        s32 next;
        u32 r0;
        u32 r1;
        f32 u;
        f32 v;
        s32 i;
        f32 h0;
        f32 h1;
        f32 h;
        f32 len;
        f32 uu;
        f32 off;
        (next = (s32)((((((s32)(idx)) + 1) < ((s32)(pp_ld_u16(pp_ld_u32(0x801526F0u))))) ? (((s32)(idx)) + 1) : 0)));
        (r0 = (u32)((pp_ld_u32(0x80152034u) + (u32)(idx) * 132u)));
        (r1 = (u32)((pp_ld_u32(0x80152034u) + (u32)(next) * 132u)));
        pp_vector_diff_process((r0 + 0 /*.pos*/), ((r0 + 12 /*.uvs*/) + (u32)(0) * 12u), pos, (_fp + 96));
        (len = (f32)(((pp_ld_f32(((_fp + 96) + (u32)(0) * 4u)) * ((pp_ld_f32((r0 + 96 /*.skew1*/)) - pp_ld_f32((r0 + 92 /*.skew0*/))))) + pp_ld_f32((r0 + 88 /*.len0*/)))));
        (u = (f32)((((pp_ld_f32(((_fp + 96) + (u32)(2) * 4u)) - (pp_ld_f32(((_fp + 96) + (u32)(0) * 4u)) * pp_ld_f32((r0 + 92 /*.skew0*/))))) / len)));
        if ((pp_ld_f32(((_fp + 96) + (u32)(0) * 4u)) > 0x0.0p+0f))
            {
                (v = (f32)((((pp_ld_f32(((_fp + 96) + (u32)(0) * 4u)) / (((pp_ld_f32(((_fp + 96) + (u32)(2) * 4u)) * pp_ld_f32((r0 + 112 /*.wR1*/))) + pp_ld_f32((r0 + 108 /*.wR0*/))))) * 0x1.0000000000000p-1f) + 0x1.0000000000000p-1f)));
            }
        else
            {
                (v = (f32)((((pp_ld_f32(((_fp + 96) + (u32)(0) * 4u)) / (((pp_ld_f32(((_fp + 96) + (u32)(2) * 4u)) * pp_ld_f32((r0 + 104 /*.wL1*/))) + pp_ld_f32((r0 + 100 /*.wL0*/))))) * (-0x1.0000000000000p-1f)) + 0x1.0000000000000p-1f)));
            }
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai((u32)((r0 + 60 /*.fwdL*/))), pp_ai((u32)((r0 + 72 /*.fwdR*/))), pp_af(v), pp_ai((u32)((_fp + 0))));
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai((u32)((r1 + 60 /*.fwdL*/))), pp_ai((u32)((r1 + 72 /*.fwdR*/))), pp_af(v), pp_ai((u32)((_fp + 12))));
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai((u32)((_fp + 0))), pp_ai((u32)((_fp + 12))), pp_af(u), pp_ai((u32)((_fp + 48))));
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai((u32)((r0 + 48 /*.right*/))), pp_ai((u32)((r1 + 48 /*.right*/))), pp_af(u), pp_ai((u32)((_fp + 24))));
        pp_st_f32(((_fp + 36) + (u32)(0) * 4u), ((pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(2) * 4u))) - (pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(1) * 4u)))));
        pp_st_f32(((_fp + 36) + (u32)(1) * 4u), ((pp_ld_f32(((_fp + 48) + (u32)(2) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(0) * 4u))) - (pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(2) * 4u)))));
        pp_st_f32(((_fp + 36) + (u32)(2) * 4u), ((pp_ld_f32(((_fp + 48) + (u32)(0) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(1) * 4u))) - (pp_ld_f32(((_fp + 48) + (u32)(1) * 4u)) * pp_ld_f32(((_fp + 24) + (u32)(0) * 4u)))));
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32(((outMat + (u32)(0) * 12u) + (u32)(i) * 4u), pp_ld_f32(((_fp + 24) + (u32)(i) * 4u)));
                pp_st_f32(((outMat + (u32)(1) * 12u) + (u32)(i) * 4u), pp_ld_f32(((_fp + 36) + (u32)(i) * 4u)));
                pp_st_f32(((outMat + (u32)(2) * 12u) + (u32)(i) * 4u), pp_ld_f32(((_fp + 48) + (u32)(i) * 4u)));
            }
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32(((_fp + 60) + (u32)(i) * 4u), (pp_ld_f32(((r0 + 0 /*.pos*/) + (u32)(i) * 4u)) + (pp_ld_f32(((r0 + 48 /*.right*/) + (u32)(i) * 4u)) * ((((v - 0x1.0000000000000p-1f)) * pp_ld_f32((r0 + 84 /*.halfWidth*/)))))));
            }
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                pp_st_f32(((_fp + 72) + (u32)(i) * 4u), (pp_ld_f32(((r1 + 0 /*.pos*/) + (u32)(i) * 4u)) + (pp_ld_f32(((r1 + 48 /*.right*/) + (u32)(i) * 4u)) * ((((v - 0x1.0000000000000p-1f)) * pp_ld_f32((r1 + 84 /*.halfWidth*/)))))));
            }
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai((u32)((_fp + 60))), pp_ai((u32)((_fp + 72))), pp_af(u), pp_ai((u32)((_fp + 84))));
        (h0 = (f32)((pp_ld_f32((r0 + 116 /*.hL*/)) + (((pp_ld_f32((r0 + 120 /*.hR*/)) - pp_ld_f32((r0 + 116 /*.hL*/)))) * v))));
        (h1 = (f32)((-((pp_ld_f32((r1 + 116 /*.hL*/)) + (((pp_ld_f32((r1 + 120 /*.hR*/)) - pp_ld_f32((r1 + 116 /*.hL*/)))) * v))))));
        (uu = (f32)((u * u)));
        (off = (f32)(((((((u * uu) * ((h0 + h1))) - (uu * (((h0 + h0) + h1)))) + (u * h0))) * len)));
        for ((i = (s32)(0)); (i < 3); (i++))
            {
                ({ u32 _t1 = ((_fp + 84) + (u32)(i) * 4u); pp_st_f32(_t1, (f32)((f32)pp_ld_f32(_t1) - (f32)((off * pp_ld_f32(((outMat + (u32)(1) * 12u) + (u32)(i) * 4u)))))); });
            }
        pp_vector_diff_process((_fp + 84), (outMat + (u32)(0) * 12u), pos, outPos);
    }
}

PPRet pp_thunk_traction_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_traction_control((s32)a[0].v.i, (u16)a[1].v.i, (u32)a[2].v.i, (u32)a[3].v.i, (u32)a[4].v.i);
    return r;
}
const PPPortInfo pp_info_traction_control = { "traction_control", 0x800ACC18u, "iiiii", 'v', 32, pp_thunk_traction_control, 'g' };
