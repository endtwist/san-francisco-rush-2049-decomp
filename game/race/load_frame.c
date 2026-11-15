/* gamecore/race/load_frame.c — hand ports of race-frame functions that the first seconds after
 * the race load reach as production stubs (load10 lane, docs/077 sec. 6). Validated by
 * gamecore/race/test/oracle_load.c (ROM-vs-C, real states + designed perturbations, branch
 * coverage) and test/mutate_load.py; registered by gamecore/ported/hand/load10_adapters.c.
 *
 * ---- 0x800AEB54 (registry label "camera_position_update"; func_800AEB54) -----------------
 * The battle line-of-sight matrix of the human players, every race frame:
 *   the 16 bytes 0x801613C0..0x801613CF = 0 (a 4 x 4 byte matrix, row = player);
 *   unless s8 0x801613A8 == 0 or game mode s32 0x8014A110 != 6:
 *   for i = 0 .. humans - 2 (s16 0x8014A108, re-read after every test): eye_i = the position
 *   of player i's record 0x80152818 + 0x3B8 i (f32 +8, +0xC + 5.0, +0x10); when humans >= 2,
 *   for j = 1 .. humans - 1 (the ROM starts j at 1 for every i, so i == j is tested too and a
 *   pair can be tested twice): eye_j likewise from record 0x80152BD0 + 0x3B8 (j - 1); the
 *   world ray test 0x800ADD58 (eye_i, eye_j, out sp+0x68, 0.5f, 0, 0xFFFF) != 0 ->
 *   matrix[i][j] = matrix[j][i] = 1.
 * Frame 0xB0 (ROM): eye_i at sp+0x98, eye_j at sp+0x8C, the ray result at sp+0x68, the record
 * pointer spilled at sp+0x5C, stack arguments sp+0x10 / sp+0x14. */
#include "ported/rt/pp_rt.h"

#define LOS 0x801613C0u
#define PREC 0x80152818u      /* player records, 0x3B8 bytes */

/* 0x800AEB54 */
void race_frame_human_visibility(void)
{
    PP_FRAME_ROM(sp, 0xB0);   /* frame */
    for (u32 a = LOS; a < LOS + 16u; a++) pp_st_u8(a, 0);
    if (pp_ld_s8(0x801613A8u) == 0) return;
    if (pp_ld_s32(0x8014A110u) != 6) return;
    s32 n = pp_ld_s16(0x8014A108u);
    s32 last = n - 1;
    if (last <= 0) return;
    s32 i = 0;
    u32 pi = PREC;
    do {
        f32 yi = pp_ld_f32(pi + 0xC) + 5.0f;
        pp_st_f32(sp + 0x98, pp_ld_f32(pi + 8));
        pp_st_f32(sp + 0x9C, yi);
        pp_st_f32(sp + 0xA0, pp_ld_f32(pi + 0x10));
        if (n >= 2) {
            pp_st_u32(sp + 0x5C, pi);
            s32 j = 1;
            u32 pj = PREC + 0x3B8u;
            do {
                f32 yj = pp_ld_f32(pj + 0xC) + 5.0f;
                pp_st_u32(sp + 0x14, 0xFFFFu);
                pp_st_f32(sp + 0x90, yj);
                pp_st_u32(sp + 0x10, 0);
                pp_st_f32(sp + 0x8C, pp_ld_f32(pj + 8));
                pp_st_f32(sp + 0x94, pp_ld_f32(pj + 0x10));
                if (pp_call_i(0x800ADD58u, "iiifii", "input_deadzone_apply", 6, pp_ai(sp + 0x98), pp_ai(sp + 0x8C),
                              pp_ai(sp + 0x68), pp_af(0.5f), pp_ai(0), pp_ai(0xFFFFu)) != 0) {
                    pp_st_u8(LOS + 4u * (u32)i + (u32)j, 1);
                    pp_st_u8(LOS + 4u * (u32)j + (u32)i, 1);
                }
                n = pp_ld_s16(0x8014A108u);
                j++;
                pj += 0x3B8u;
            } while (j < n);
            last = n - 1;
            pi = pp_ld_u32(sp + 0x5C);
        }
        i++;
        pi += 0x3B8u;
    } while (i < last);
}

/* ---- 0x800AD4C8 (func_800AD4C8; the first own stub of every race mode and attract on the
 * power-on path, docs/077 sec. 11.3) ------------------------------------------------------
 * A leaf with an IPA float: the squared tolerance arrives in f18 (gamecore/wave2/vehicle
 * argmaps.txt "func_800AD4C8 args=a0,a1,a2,f18"); it also clobbers f20 (= 0.0, not saved; no
 * host effect). e = a0 (f32 x +0, z +8), p = a1, out = a2:
 *   t = (e.z * p.z + p.x * e.x) / (e.z^2 + e.x^2)
 *   t < 0: out = (f32 0x801141B0 - p.x, 0, f32 0x801141B8 - p.z)
 *   t > 1: out = (e.x - p.x, 0, e.z - p.z)
 *   else : out = (e.x t - p.x, 0, e.z t - p.z)
 *   -> 0 when tol <= out.z^2 + out.x^2, else 1.
 * The ROM stores out.y before out.x in every branch and re-reads e.z / p.z from memory after
 * the out.x store (out may alias e / p): reproduced. */
s32 race_frame_edge_near(u32 e, u32 p, u32 out, f32 tol)
{
    f32 ez = pp_ld_f32(e + 8), ex = pp_ld_f32(e);
    f32 pz = pp_ld_f32(p + 8), px = pp_ld_f32(p);
    f32 len2 = ez * ez + ex * ex;
    f32 t = (ez * pz + px * ex) / len2;
    if (t < 0.0f) {
        pp_st_f32(out + 4, 0.0f);
        pp_st_f32(out, pp_ld_f32(0x801141B0u) - px);
        pp_st_f32(out + 8, pp_ld_f32(0x801141B8u) - pp_ld_f32(p + 8));
    } else if (1.0f < t) {
        pp_st_f32(out + 4, 0.0f);
        pp_st_f32(out, ex - px);
        pp_st_f32(out + 8, pp_ld_f32(e + 8) - pp_ld_f32(p + 8));
    } else {
        pp_st_f32(out + 4, 0.0f);
        pp_st_f32(out, ex * t - px);
        pp_st_f32(out + 8, pp_ld_f32(e + 8) * t - pp_ld_f32(p + 8));
    }
    f32 oz = pp_ld_f32(out + 8), ox = pp_ld_f32(out);
    return (tol <= oz * oz + ox * ox) ? 0 : 1;
}
