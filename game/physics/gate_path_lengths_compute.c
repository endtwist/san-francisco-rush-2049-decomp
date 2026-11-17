/*
 * gate_path_lengths_compute — computes the length of each route section.
 *
 * Walks the checkpoint-track header at 0x80151CE8 (80-byte section records, count
 * at +8) twice (offsets 0 and 2 into the section's s16 pair at +42): for each
 * section it sums the lengths of the route-point segments (points at 0x8012E5EC,
 * 8 bytes each) divided by (weight byte * the constant at 0x80123DF4) and stores
 * the result at +42+offset; the last segment goes through path_point_next. It
 * then sets the header's first value to its +42 value plus 10 and adds one
 * thirtieth of the sum of the sections' +44 values to it and to the +44 value of
 * the section named by the halfword at 0x80151CEC. The IPA
 * callers pass no arguments.
 *
 * ROM: 0x800B93A8 (920 bytes)
 */
#include "pp_rt.h"

void pp_gate_path_lengths_compute(void);

void pp_gate_path_lengths_compute(void)
{
    {
        f32 sp20;
        f32 sp1C;
        f32 sp18;
        f32 temp_f0;
        f32 temp_f0_2;
        f32 temp_f0_3;
        f32 temp_f10;
        f32 temp_f22;
        f32 temp_f6;
        f32 temp_f8;
        f32 temp_f8_2;
        f32 var_f20;
        f32 var_f20_2;
        f32 var_f6;
        f32 var_f8;
        u32 var_s3;
        s16 temp_a0_2;
        s16 var_a0;
        s16 var_v0_2;
        s16 var_v0_3;
        s16 var_v0_4;
        s16 var_v1;
        s16 var_v1_3;
        s32 temp_a0;
        s32 temp_s0;
        s32 var_s5;
        s32 var_s6;
        s32 var_v0;
        u16 var_a0_2;
        u8 temp_t6;
        u8 temp_t8;
        u32 temp_s2;
        u32 temp_v0;
        u32 temp_v1;
        u32 var_v1_2;
        temp_f22 = pp_ld_f32(0x80123DF4u);
        var_s5 = 0;
        var_s3 = 0x80151CE8u;
        var_a0 = pp_ld_s16(0x80151CEEu);
loop_1:
        var_v0 = var_a0 == 0;
        if (var_v0 == 0)
            {
                var_v0 = var_s5 != 0;
            }
        var_s6 = var_v0;
        if (var_s5 == 0)
            {
                var_v1 = var_a0;
            }
        else
            {
                var_v1 = pp_ld_s16(0x80151CECu);
            }
loop_6:
        var_v0_2 = (s16)(var_v1 + 1);
        if (var_v1 + 1 == pp_ld_s16(var_s3 + 8 * 1u))
            {
                var_v0_2 = pp_ld_s16(var_s3 + 2 * 1u);
            }
        if (var_v0_2 < var_v1)
            {
                var_a0_2 = pp_ld_u16(0x8012E5E8u);
            }
        else
            {
                var_a0_2 = (u16)pp_ld_s16(var_s3 + (u32)(var_v0_2 * 80) * 1u + 48 * 1u);
            }
        temp_a0 = var_a0_2 - 1;
        temp_s2 = var_s3 + (u32)(var_v1 * 80) * 1u;
        var_v0_3 = pp_ld_s16(temp_s2 + 48 * 1u);
        var_f20 = 0.0f;
        if (var_v0_3 < temp_a0)
            {
                var_v1_2 = pp_ld_u32(0x8012E5ECu) + (u32)(var_v0_3 * 8) * 1u;
                do
                    {
                        temp_f6 = (f32)(pp_ld_s16(var_v1_2 + 8 * 1u) - pp_ld_s16(var_v1_2 + 0 * 1u));
                        sp18 = temp_f6;
                        temp_f10 = (f32)(pp_ld_s16(var_v1_2 + 10 * 1u) - pp_ld_s16(var_v1_2 + 2 * 1u));
                        sp1C = temp_f10;
                        temp_f8 = (f32)(pp_ld_s16(var_v1_2 + 12 * 1u) - pp_ld_s16(var_v1_2 + 4 * 1u));
                        sp20 = temp_f8;
                        temp_t6 = pp_ld_u8(var_v1_2 + 6 * 1u);
                        var_f8 = (f32)temp_t6;
                        temp_f0 = sqrtf(temp_f8 * temp_f8 + (temp_f6 * temp_f6 + temp_f10 * temp_f10));
                        if (temp_t6 < 0)
                            {
                                var_f8 = var_f8 + 4.2949673e9f;
                            }
                        var_v0_3 = (s16)(var_v0_3 + 1);
                        var_v1_2 = var_v1_2 + 8 * 1u;
                        var_f20 = var_f20 + temp_f0 / (var_f8 * temp_f22);
                    }
                while (var_v0_3 < temp_a0);
            }
        temp_s0 = var_v0_3 * 8;
        sp18 = (f32)(pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)((s32)pp_call_i(0x800B9338u, "ii", "path_point_next", 2, pp_ai((u32)(s32)var_v0_3), pp_ai(0)) * 8) * 1u + 0 * 1u) - pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)temp_s0 * 1u + 0 * 1u));
        sp1C = (f32)(pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)((s32)pp_call_i(0x800B9338u, "ii", "path_point_next", 2, pp_ai((u32)(s32)var_v0_3), pp_ai(0)) * 8) * 1u + 2 * 1u) - pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)temp_s0 * 1u + 2 * 1u));
        temp_v1 = pp_ld_u32(0x8012E5ECu) + (u32)temp_s0 * 1u;
        temp_f8_2 = (f32)(pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)((s32)pp_call_i(0x800B9338u, "ii", "path_point_next", 2, pp_ai((u32)(s32)var_v0_3), pp_ai(0)) * 8) * 1u + 4 * 1u) - pp_ld_s16(temp_v1 + 4 * 1u));
        sp20 = temp_f8_2;
        temp_t8 = pp_ld_u8(temp_v1 + 6 * 1u);
        var_f6 = (f32)temp_t8;
        temp_f0_2 = sqrtf(temp_f8_2 * temp_f8_2 + (sp18 * sp18 + sp1C * sp1C));
        if (temp_t8 < 0)
            {
                var_f6 = var_f6 + 4.2949673e9f;
            }
        var_v1 = var_v0_2;
        pp_st_s16(temp_s2 + (u32)var_s5 * 1u + 42 * 1u, (s16)pp_f2i_s32(var_f20 + temp_f0_2 / (var_f6 * temp_f22)));
        var_a0 = pp_ld_s16(0x80151CECu);
        if (var_v0_2 != var_a0)
            {
                goto loop_6;
            }
        if (var_s6 == 0)
            {
                var_s6 = 1;
                goto loop_6;
            }
        var_s5 = var_s5 + 2;
        if (var_s5 < 4)
            {
                var_s3 = 0x80151CE8u;
                goto loop_1;
            }
        temp_a0_2 = pp_ld_s16(0x80151CECu);
        var_v1_3 = temp_a0_2;
        pp_st_s16(var_s3 + 0 * 1u, (s16)(pp_ld_s16(var_s3 + 42 * 1u) + 10));
        var_f20_2 = 0.0f;
        do
            {
                var_v0_4 = (s16)(var_v1_3 + 1);
                var_f20_2 = var_f20_2 + (f32)pp_ld_s16(var_s3 + (u32)(var_v1_3 * 80) * 1u + 44 * 1u);
                if (var_v1_3 == pp_ld_s16(var_s3 + 8 * 1u) - 1)
                    {
                        var_v0_4 = pp_ld_s16(var_s3 + 2 * 1u);
                    }
                var_v1_3 = var_v0_4;
            }
        while (var_v0_4 != temp_a0_2);
        temp_f0_3 = var_f20_2 / 3.0e1f;
        temp_v0 = var_s3 + (u32)(temp_a0_2 * 80) * 1u;
        pp_st_s16(var_s3 + 0 * 1u, (s16)pp_f2i_s32((f32)pp_ld_s16(var_s3 + 0 * 1u) + temp_f0_3));
        pp_st_s16(temp_v0 + 44 * 1u, (s16)pp_f2i_s32((f32)pp_ld_s16(temp_v0 + 44 * 1u) + temp_f0_3));
    }
}

PPRet pp_thunk_gate_path_lengths_compute(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_gate_path_lengths_compute();
    return r;
}
const PPPortInfo pp_info_gate_path_lengths_compute = { "gate_path_lengths_compute", 0x800B93A8u, "", 'v', 32, pp_thunk_gate_path_lengths_compute, 'g' };
