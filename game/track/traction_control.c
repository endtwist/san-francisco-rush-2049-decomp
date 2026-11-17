/* GENERATED FILE — build output of tools/port/gen_all.py. DO NOT EDIT.
 *   function : traction_control
 *   ROM addr : 0x800ACC18   size: 992 bytes   image: game (0x80086A50)
 *   subsystem: track
 *   source   : SFRush2049-decomp/src/blob/groups/frontier_steering_sensitivity/group.c (byte-matched; lock src/blob/groups/frontier_steering_sensitivity/group.json)
 *   generator: port.py 1.4 (26da2ad89b)
 * Hand fixes go in game/track/traction_control.c (see docs/058). */
#include "pp_rt.h"

static void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out);
static void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2);
void pp_traction_control(s32 arg0, u16 idx, u32 pos, u32 outPos, u32 outMat);

static /* vector_diff_process @ 0x800ACB74: mechanically ported by port.py */
void pp_vector_diff_process(u32 origin, u32 basis, u32 position, u32 out)
{
    PP_FRAME(_fp, 16);
    {
        pp_st_f32(_fp + 0 + 0 * 4u, pp_ld_f32(position + 0 * 4u) - pp_ld_f32(origin + 0 * 4u));
        pp_st_f32(_fp + 0 + 1 * 4u, pp_ld_f32(position + 1 * 4u) - pp_ld_f32(origin + 1 * 4u));
        pp_st_f32(_fp + 0 + 2 * 4u, pp_ld_f32(position + 2 * 4u) - pp_ld_f32(origin + 2 * 4u));
        pp_func_800A61B0(_fp + 0, out, basis);
    }
}

static /* func_800A61B0 @ 0x800A61B0: mechanically ported by port.py */
void pp_func_800A61B0(u32 arg0, u32 arg1, u32 arg2)
{
    {
        pp_st_f32(arg1 + 0 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 0 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 1 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 2 * 4u));
        pp_st_f32(arg1 + 1 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 3 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 4 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 5 * 4u));
        pp_st_f32(arg1 + 2 * 4u, (pp_ld_f32(arg0 + 0 * 4u) * pp_ld_f32(arg2 + 6 * 4u) + pp_ld_f32(arg0 + 1 * 4u) * pp_ld_f32(arg2 + 7 * 4u)) + pp_ld_f32(arg0 + 2 * 4u) * pp_ld_f32(arg2 + 8 * 4u));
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
        next = idx + 1 < pp_ld_u16(pp_ld_u32(0x801526F0u)) ? idx + 1 : 0;
        r0 = pp_ld_u32(0x80152034u) + idx * 132u;
        r1 = pp_ld_u32(0x80152034u) + (u32)next * 132u;
        pp_vector_diff_process(r0 + 0 /*.pos*/, r0 + 12 /*.uvs*/ + 0 * 12u, pos, _fp + 96);
        len = pp_ld_f32(_fp + 96 + 0 * 4u) * (pp_ld_f32(r0 + 96 /*.skew1*/) - pp_ld_f32(r0 + 92 /*.skew0*/)) + pp_ld_f32(r0 + 88 /*.len0*/);
        u = (pp_ld_f32(_fp + 96 + 2 * 4u) - pp_ld_f32(_fp + 96 + 0 * 4u) * pp_ld_f32(r0 + 92 /*.skew0*/)) / len;
        if (pp_ld_f32(_fp + 96 + 0 * 4u) > 0.0f)
            {
                v = (pp_ld_f32(_fp + 96 + 0 * 4u) / (pp_ld_f32(_fp + 96 + 2 * 4u) * pp_ld_f32(r0 + 112 /*.wR1*/) + pp_ld_f32(r0 + 108 /*.wR0*/))) * 0.5f + 0.5f;
            }
        else
            {
                v = (pp_ld_f32(_fp + 96 + 0 * 4u) / (pp_ld_f32(_fp + 96 + 2 * 4u) * pp_ld_f32(r0 + 104 /*.wL1*/) + pp_ld_f32(r0 + 100 /*.wL0*/))) * -0.5f + 0.5f;
            }
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai(r0 + 60 /*.fwdL*/), pp_ai(r0 + 72 /*.fwdR*/), pp_af(v), pp_ai(_fp + 0));
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai(r1 + 60 /*.fwdL*/), pp_ai(r1 + 72 /*.fwdR*/), pp_af(v), pp_ai(_fp + 12));
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai(_fp + 0), pp_ai(_fp + 12), pp_af(u), pp_ai(_fp + 48));
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai(r0 + 48 /*.right*/), pp_ai(r1 + 48 /*.right*/), pp_af(u), pp_ai(_fp + 24));
        pp_st_f32(_fp + 36 + 0 * 4u, pp_ld_f32(_fp + 48 + 1 * 4u) * pp_ld_f32(_fp + 24 + 2 * 4u) - pp_ld_f32(_fp + 48 + 2 * 4u) * pp_ld_f32(_fp + 24 + 1 * 4u));
        pp_st_f32(_fp + 36 + 1 * 4u, pp_ld_f32(_fp + 48 + 2 * 4u) * pp_ld_f32(_fp + 24 + 0 * 4u) - pp_ld_f32(_fp + 48 + 0 * 4u) * pp_ld_f32(_fp + 24 + 2 * 4u));
        pp_st_f32(_fp + 36 + 2 * 4u, pp_ld_f32(_fp + 48 + 0 * 4u) * pp_ld_f32(_fp + 24 + 1 * 4u) - pp_ld_f32(_fp + 48 + 1 * 4u) * pp_ld_f32(_fp + 24 + 0 * 4u));
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(outMat + 0 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 24 + (u32)i * 4u));
                pp_st_f32(outMat + 1 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 36 + (u32)i * 4u));
                pp_st_f32(outMat + 2 * 12u + (u32)i * 4u, pp_ld_f32(_fp + 48 + (u32)i * 4u));
            }
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 60 + (u32)i * 4u, pp_ld_f32(r0 + 0 /*.pos*/ + (u32)i * 4u) + pp_ld_f32(r0 + 48 /*.right*/ + (u32)i * 4u) * ((v - 0.5f) * pp_ld_f32(r0 + 84 /*.halfWidth*/)));
            }
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 72 + (u32)i * 4u, pp_ld_f32(r1 + 0 /*.pos*/ + (u32)i * 4u) + pp_ld_f32(r1 + 48 /*.right*/ + (u32)i * 4u) * ((v - 0.5f) * pp_ld_f32(r1 + 84 /*.halfWidth*/)));
            }
        pp_call_v(0x800ACBC4u, "iifi", "func_800ACBC4", 4, pp_ai(_fp + 60), pp_ai(_fp + 72), pp_af(u), pp_ai(_fp + 84));
        h0 = pp_ld_f32(r0 + 116 /*.hL*/) + (pp_ld_f32(r0 + 120 /*.hR*/) - pp_ld_f32(r0 + 116 /*.hL*/)) * v;
        h1 = -(pp_ld_f32(r1 + 116 /*.hL*/) + (pp_ld_f32(r1 + 120 /*.hR*/) - pp_ld_f32(r1 + 116 /*.hL*/)) * v);
        uu = u * u;
        off = (((u * uu) * (h0 + h1) - uu * ((h0 + h0) + h1)) + u * h0) * len;
        for (i = 0; i < 3; i++)
            {
                pp_st_f32(_fp + 84 + (u32)i * 4u, pp_ld_f32(_fp + 84 + (u32)i * 4u) - off * pp_ld_f32(outMat + 1 * 12u + (u32)i * 4u));
            }
        pp_vector_diff_process(_fp + 84, outMat + 0 * 12u, pos, outPos);
    }
}

PPRet pp_thunk_traction_control(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_traction_control((s32)a[0].v.i, (u16)a[1].v.i, a[2].v.i, a[3].v.i, a[4].v.i);
    return r;
}
const PPPortInfo pp_info_traction_control = { "traction_control", 0x800ACC18u, "iiiii", 'v', 32, pp_thunk_traction_control, 'g' };
