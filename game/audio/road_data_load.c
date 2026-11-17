/*
 * road_data_load — parses the road-graph data of a loaded track.
 *
 * With no_hud (0x80114650) clear it reads the track blob at *0x80153F20 + 812:
 * a 16-byte header copied to map_net (0x801407F0), the section records (pointer
 * saved at 0x80153E80), a u16 count (0x801527A4) followed by the 6-byte point
 * array (pointer at 0x801409E8, also stored in the header), the per-section
 * point pointers, and four lists with an 8-byte header each (copied to
 * 0x8012E5E8, counts to 0x801527D0, data pointers to 0x80153EF8). Either way it
 * ends by calling gate_cross_indices_update(-1), road_graph_link_build,
 * track_bounds_compute and gate_path_lengths_compute.
 *
 * gate_path_lengths_compute (static) walks the cp_hdr sections in loop order and sums
 * segment lengths along the point lists (sqrt of the squared s16 deltas divided
 * by a per-segment weight byte times the constant at 0x80123DF4), storing the
 * sums as s16 at +42 and +44 of each section; it then sets the header's first
 * field to the first section's +42 value plus 10 and adds a share (the +44
 * values summed, divided by 30) to it and to the selected section's +44.
 * path_point_next returns the section after one, or the first section of the
 * list at its end.
 *
 * ROM: 0x800BAAA0 (696 bytes)
 * ROM: 0x800B93A8 (920 bytes)  gate_path_lengths_compute
 * ROM: 0x800B9338 (112 bytes)  path_point_next
 */
#include "pp_rt.h"

static void pp_gate_path_lengths_compute(void);
static s16 pp_path_point_next(s16 arg0, s16 arg1);
void pp_road_data_load(void);

static void pp_gate_path_lengths_compute(void)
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
        s32 temp_a0_2;
        s32 var_a0;
        s32 var_v0_2;
        s32 var_v0_3;
        s32 var_v0_4;
        s32 var_v1;
        s32 var_v1_3;
        s32 temp_a0;
        s32 temp_s0;
        s32 var_s5;
        s32 var_s6;
        s32 var_v0;
        u16 var_a0_2;
        u32 temp_t6;
        u32 temp_t8;
        u32 temp_s2;
        u32 temp_v0;
        u32 temp_v1;
        u32 var_v1_2;
        temp_f22 = pp_ld_f32(0x80123DF4u);
        var_s5 = 0;
        var_s3 = 0x80151CE8u;
        var_a0 = pp_ld_s16(var_s3 + 6 * 1u);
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
                var_v1 = pp_ld_s16(var_s3 + 4 * 1u);
            }
loop_6:
        var_v0_2 = var_v1 + 1;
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
                        var_v0_3 = var_v0_3 + 1;
                        var_v1_2 = var_v1_2 + 8 * 1u;
                        var_f20 = var_f20 + temp_f0 / (var_f8 * temp_f22);
                    }
                while (var_v0_3 < temp_a0);
            }
        temp_s0 = var_v0_3 * 8;
        sp18 = (f32)(pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)(pp_path_point_next((s16)var_v0_3, 0) * 8) * 1u + 0 * 1u) - pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)temp_s0 * 1u + 0 * 1u));
        sp1C = (f32)(pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)(pp_path_point_next((s16)var_v0_3, 0) * 8) * 1u + 2 * 1u) - pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)temp_s0 * 1u + 2 * 1u));
        temp_v1 = pp_ld_u32(0x8012E5ECu) + (u32)temp_s0 * 1u;
        temp_f8_2 = (f32)(pp_ld_s16(pp_ld_u32(0x8012E5ECu) + (u32)(pp_path_point_next((s16)var_v0_3, 0) * 8) * 1u + 4 * 1u) - pp_ld_s16(temp_v1 + 4 * 1u));
        sp20 = temp_f8_2;
        temp_t8 = pp_ld_u8(temp_v1 + 6 * 1u);
        var_f6 = (f32)temp_t8;
        temp_f0_2 = sqrtf(temp_f8_2 * temp_f8_2 + (sp18 * sp18 + sp1C * sp1C));
        var_v1 = var_v0_2;
        pp_st_s16(temp_s2 + (u32)var_s5 * 1u + 42 * 1u, (s16)pp_f2i_s32(var_f20 + temp_f0_2 / (var_f6 * temp_f22)));
        var_a0 = pp_ld_s16(var_s3 + 4 * 1u);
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
                var_a0 = pp_ld_s16(var_s3 + 6 * 1u);
                goto loop_1;
            }
        temp_a0_2 = var_a0;
        var_v1_3 = temp_a0_2;
        pp_st_s16(var_s3 + 0 * 1u, (s16)(pp_ld_s16(var_s3 + 42 * 1u) + 10));
        var_f20_2 = 0.0f;
        do
            {
                var_v0_4 = var_v1_3 + 1;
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

static s16 pp_path_point_next(s16 arg0, s16 arg1)
{
    {
        if (arg0 + 1 == pp_ld_u16(0x8012E5E8u + (u32)(arg1 * 8) * 1u))
            {
                return pp_ld_s16((u32)(pp_ld_s16(0x80151CE8u + 2 * 1u) * 80) * 1u + (0, 0x80151CE8u) + (u32)(arg1 * 2) * 1u + 48 * 1u);
            }
        return (s16)(((u32)arg0 & 4294967295u) + 1);
    }
}

void pp_road_data_load(void)
{
    {
        u32 header = 0x801407F0u;
        s16 var_s0;
        s16 var_s0_2;
        s16 var_s2;
        s16 var_v0;
        s32 var_v0_2;
        u32 temp_s3;
        u32 temp_s3_2;
        u32 temp_s3_3;
        u32 temp_s3_4;
        u32 temp_s3_5;
        s32 temp_v0;
        u32 var_s3;
        u32 var_v1;
        u32 temp_s1;
        u16 temp_v1;
        if ((s8)pp_ld_u8(0x80114650u) != 0)
            {
                pp_gate_path_lengths_compute();
                (s32)pp_call_i(0x800BA7C4u, "i", "gate_cross_indices_update", 1, pp_ai((u32)-1));
                (s32)pp_call_i(0x800B9D68u, "", "road_graph_link_build", 0);
                (s32)pp_call_i(0x800B9740u, "", "track_bounds_compute", 0);
                pp_gate_path_lengths_compute();
                return;
            }
        temp_s3 = pp_ld_u32(0x80153F20u) + 812 * 1u;
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(header), pp_ai(temp_s3), pp_ai(16));
        temp_s3_2 = temp_s3 + 16 * 1u;
        pp_st_u32(0x80153E80u, temp_s3_2);
        temp_s3_3 = temp_s3_2 + (u32)(pp_ld_u8(header + 8 /*.sections*/) * 16) * 1u;
        var_s0 = 0;
        if (pp_ld_u8(header + 8 /*.sections*/) > 0)
            {
                do
                    {
                        var_s0 = (s16)(var_s0 + 1);
                    }
                while (var_s0 < pp_ld_u8(header + 8 /*.sections*/));
                var_s0 = 0;
            }
        pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(0x801527A4u), pp_ai(temp_s3_3), pp_ai(2));
        temp_s3_4 = temp_s3_3 + 2 * 1u;
        pp_st_u32(0x801409E8u, temp_s3_4);
        var_s3 = temp_s3_4 + (u32)(pp_ld_u16(header + 0 /*.pointCount*/) * 6) * 1u;
        if (pp_ld_u16(0x801527A4u) > 0)
            {
                do
                    {
                        var_v0 = 0;
loop_7:
                        var_v0 = (s16)(var_v0 + 1);
                        if (var_v0 < 3)
                            {
                                goto loop_7;
                            }
                        var_s0 = (s16)(var_s0 + 1);
                    }
                while (var_s0 < pp_ld_u16(0x801527A4u));
                var_s0 = 0;
            }
        pp_st_u32(header + 4 /*.points*/, pp_ld_u32(0x801409E8u));
        var_v1 = 0;
        if (pp_ld_u8(header + 8 /*.sections*/) > 0)
            {
                var_v1 = pp_ld_u32(0x80153E80u);
                pp_st_u32(header + 12 /*.records*/, var_v1);
            }
        else
            {
                pp_st_u32(0x80153E80u, 0);
                pp_st_u32(header + 12 /*.records*/, 0);
            }
        if (pp_ld_u8(header + 8 /*.sections*/) > 0)
            {
                do
                    {
                        temp_v0 = var_s0 * 16;
                        pp_st_s32(var_v1 + (u32)temp_v0 * 1u + 12 * 1u, (s32)var_s3);
                        var_v1 = pp_ld_u32(0x80153E80u);
                        var_s0 = (s16)(var_s0 + 1);
                        var_s3 += (u32)(pp_ld_u16(var_v1 + (u32)temp_v0 * 1u + 10 * 1u) * 6) * 1u;
                    }
                while (var_s0 < pp_ld_u8(header + 8 /*.sections*/));
            }
        var_s2 = 0;
        do
            {
                temp_s1 = (u32)(var_s2 * 8) * 1u + 0x8012E5E8u;
                var_s0_2 = 0;
                pp_call_i(0x80007C68u, "iii", "memcpy", 3, pp_ai(temp_s1), pp_ai(var_s3), pp_ai(8));
                temp_v1 = pp_ld_u16(temp_s1 + 0 * 1u);
                pp_st_s16(0x801527D0u + (u32)var_s2 * 2u, (s16)temp_v1);
                temp_s3_5 = var_s3 + 8 * 1u;
                pp_st_u32(0x80153EF8u + (u32)(var_s2 * 4) * 1u, temp_s3_5);
                pp_st_u32(temp_s1 + 4 * 1u, temp_s3_5);
                var_s3 = temp_s3_5 + (u32)(temp_v1 * 8) * 1u;
                if (temp_v1 > 0)
                    {
                        do
                            {
                                var_v0_2 = 0;
loop_19:
                                var_v0_2 = var_v0_2 + 1;
                                if (var_v0_2 < 3)
                                    {
                                        goto loop_19;
                                    }
                                var_s0_2 = (s16)(var_s0_2 + 1);
                            }
                        while (var_s0_2 < temp_v1);
                    }
                var_s2 = (s16)(var_s2 + 1);
            }
        while (var_s2 < 4);
        (s32)pp_call_i(0x800BA7C4u, "i", "gate_cross_indices_update", 1, pp_ai((u32)-1));
        (s32)pp_call_i(0x800B9D68u, "", "road_graph_link_build", 0);
        (s32)pp_call_i(0x800B9740u, "", "track_bounds_compute", 0);
        pp_gate_path_lengths_compute();
        return;
    }
}

PPRet pp_thunk_road_data_load(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_road_data_load();
    return r;
}
const PPPortInfo pp_info_road_data_load = { "road_data_load", 0x800BAAA0u, "", 'v', 32, pp_thunk_road_data_load, 'g' };
