/* wave-2 hand port (game/cars).
 *   function : respawn_node_select   ROM addr : 0x800D348C   size: 1684 bytes
 *   source   : hand-decompiled from the ROM disassembly (the dot_camera_path_contracts
 *              group body is a different shape and faults on real states).
 * IPA (-O3 group-internal) leaf of stunt_combo_display: register parameters
 * s0 = player record (0x808 B), s2/s3 = out pointers (path index / node index);
 * clobbers s1 and f20-f26 without saving them (the only caller does not rely on them).
 * Picks the respawn/marker node for the player: mode 6 (0x8014A110) samples a random
 * start (LCG 0x8011735C) and keeps the main-path node farthest from every other car;
 * mode 5 uses the player's own node (+0x7C4); otherwise the nearest main-path node
 * (0x801407F0: count, nodes of 3 x s16), then for modes != 1/4/5 and a distance > 40
 * (1600 squared) the nearest node of the side paths (0x801407F8/FC tables of 16-byte
 * entries), refined through race_branch_remap and the per-track section windows at
 * 0x80151CE8 (80-byte rows indexed by +0x7E2/+0x7E4). */
#include "pp_rt.h"

#define PATHS 0x801407F0u
#define SECT  0x80151CE8u

static f32 dist3(u32 n, f32 x, f32 y, f32 z)
{
    f32 dx = (f32)pp_ld_s16(n) - x;
    f32 dy = (f32)pp_ld_s16(n + 2) - y;
    f32 dz = (f32)pp_ld_s16(n + 4) - z;
    f32 a = dx * dx;
    f32 b = dy * dy;
    f32 s = a + b;
    f32 c = dz * dz;
    return s + c;
}

void pp_respawn_node_select(u32 s0, u32 s2, u32 s3)
{
    PP_FRAME(fp, 0xC8);
    u32 p84 = fp + 0x84, p80 = fp + 0x80;
    f32 f26 = pp_ld_f32(0x80124180u);
    s32 mode = pp_ld_s32(0x8014A110u);
    pp_st_s32(p84, -1);
    pp_st_s32(p80, 0);
    f32 best = f26;

    if (mode == 6) {
        pp_call_v(0x8038CA24u, "i", "func_8038CA24", 1, pp_ai((u32)(s32)pp_ld_s16(s0 + 0x7C6)));
        s32 cnt = pp_ld_u16(PATHS);
        f32 f24 = 0.0f;
        f32 fc = (f32)cnt;
        s32 t5 = 0;
        u32 seed = pp_ld_u32(0x8011735Cu) * 0x41C64E6Du + 0x3039u;
        pp_st_u32(0x8011735Cu, seed);
        f32 fr = (f32)(((s32)seed >> 16) & 0x7FFF);
        f32 prod = fr * fc;
        f32 f0 = prod / 32768.0f;
        if (cnt > 0) {
            s32 t4 = pp_f2i_s32(f0);
            s32 np = pp_ld_s16(0x8014A108u);
            s32 a3 = 0;
            do {
                s32 v0 = t4 + a3;
                s32 a2 = v0 < cnt ? v0 : v0 - cnt;
                best = f26;
                a3++;
                for (s32 a1 = 0; a1 < np; a1++) {
                    if (a1 == pp_ld_s16(s0 + 0x7C6))
                        continue;
                    u32 nd = pp_ld_u32(0x801407F4u) + (u32)a2 * 6u;
                    f32 nx = (f32)pp_ld_s16(nd), nz = (f32)pp_ld_s16(nd + 4);
                    u32 pr = 0x8014A250u + (u32)a1 * 0x808u;
                    f32 px, pz;
                    if (pp_ld_s16(pr + 0x6C4) >= 0) { px = pp_ld_f32(pr + 0x660); pz = pp_ld_f32(pr + 0x668); }
                    else                            { px = pp_ld_f32(pr + 0x22C); pz = pp_ld_f32(pr + 0x234); }
                    f32 dx = nx - px, dz = nz - pz;
                    f32 a = dx * dx;
                    f32 b = dz * dz;
                    f32 d = a + b;
                    if (d < best)
                        best = d;
                }
                if (f24 < best) { t5 = a2; f24 = best; }
            } while (a3 < cnt);
        }
        pp_st_s32(p80, t5);
        goto out;
    }
    if (mode == 5) {
        pp_st_s32(p80, pp_ld_s16(s0 + 0x7C4));
        goto out;
    }
    {
        s32 t3 = pp_ld_u16(PATHS);
        f32 x = pp_ld_f32(s0 + 0x66C), y = pp_ld_f32(s0 + 0x670), z = pp_ld_f32(s0 + 0x674);
        if (t3 > 0) {
            u32 nd = pp_ld_u32(PATHS + 4);
            for (s32 a3 = 0; a3 < t3; a3++, nd += 6u) {
                f32 d = dist3(nd, x, y, z);
                if (d < best) { best = d; pp_st_s32(p80, a3); }
            }
        }
        if (mode == 1 || mode == 4)
            goto out;
        if (1600.0f < best) {
            s32 t0 = pp_ld_u8(PATHS + 8);
            u32 a2 = pp_ld_u32(PATHS + 0xC);
            for (s32 a1 = 0; a1 < t0; a1++, a2 += 0x10u) {
                s32 n = pp_ld_u16(a2 + 0xA);
                u32 v1 = 0;
                for (s32 a3 = 0; a3 < n; a3++, v1 += 6u) {
                    f32 d = dist3(pp_ld_u32(a2 + 0xC) + v1, x, y, z);
                    if (d < best) {
                        pp_st_s32(p80, a3);
                        pp_st_s32(p84, a1);
                        best = d;
                        n = pp_ld_u16(a2 + 0xA);
                    }
                }
            }
        }
        s32 k = pp_ld_s32(p84);
        if (k >= 0 && pp_ld_u8(pp_ld_u32(PATHS + 0xC) + (u32)k * 16u) == 0)
            pp_call_i(0x800D3430u, "iiiii", "race_branch_remap", 5, pp_ai((u32)k), pp_ai(pp_ld_u32(p80)),
                      pp_ai(p84), pp_ai(p80), pp_ai(1));
        k = pp_ld_s32(p84);
        if (k >= 0 && pp_ld_u8(pp_ld_u32(PATHS + 0xC) + (u32)k * 16u) == 2)
            goto out;
        k = pp_ld_s32(p84);
        if (k >= 0) {
            s32 a0 = pp_ld_s16(s0 + 0x7E2);
            u32 v1 = SECT + (u32)a0 * 80u;
            s32 t0 = k + 5;
            if (pp_ld_s16(v1 + (u32)k * 2u + 0x38) >= 0) {
                u32 a1o = (u32)t0 * 2u;
                u32 a0p = SECT + (u32)(s32)pp_ld_s16(s0 + 0x7E4) * 80u;
                s32 a2 = pp_ld_s16(a0p + a1o + 0x2E);
                s32 t7 = pp_ld_s32(p80);
                if (a2 >= 0) {
                    s32 v0 = pp_ld_s16(v1 + a1o + 0x2E);
                    s32 a3 = v0;
                    if (!(t7 < v0) && !(a2 < t7))
                        goto l3a00;
                    if (a2 < v0)
                        goto l3a00;
                    best = f26;
                    u32 a1 = pp_ld_u32(PATHS + 0xC) + (u32)pp_ld_s32(p84) * 16u;
                    u32 vo = (u32)v0 * 6u;
                    s32 lim;
                    do {
                        f32 d = dist3(pp_ld_u32(a1 + 0xC) + vo, x, y, z);
                        if (d < best) {
                            pp_st_s32(p80, a3);
                            best = d;
                            a0p = SECT + (u32)(s32)pp_ld_s16(s0 + 0x7E4) * 80u;
                        }
                        lim = pp_ld_s16(a0p + a1o + 0x2E);
                        a3++;
                        vo += 6u;
                    } while (!(lim < a3));
                } else {
                    s32 v0 = pp_ld_s16(v1 + a1o + 0x2E);
                    if (t7 < v0)
                        pp_st_s32(p80, v0);
                }
            } else {
                u32 rp = SECT + (u32)(s32)pp_ld_s16(s0 + 0x7E4) * 80u;
                if (pp_ld_s16(rp + (u32)t0 * 2u + 0x2E) < 0) {
                    if (a0 != pp_ld_s8(pp_ld_u32(PATHS + 0xC) + (u32)k * 16u + 8)) {
                        pp_st_s32(p84, -1);
                        pp_st_s32(p80, -1);
                    }
                }
            }
        }
l3a00:
        if (pp_ld_s32(p84) < 0) {
            s32 v0 = pp_ld_s16(s0 + 0x7E4), a0 = pp_ld_s16(s0 + 0x7E2);
            s32 v1;
            if (v0 < a0) v1 = pp_ld_u16(PATHS);
            else         v1 = pp_ld_s16(SECT + (u32)v0 * 80u + 0x2E);
            v0 = pp_ld_s16(SECT + (u32)a0 * 80u + 0x2E);
            s32 a3 = v0;
            s32 t7 = pp_ld_s32(p80);
            if (!(t7 < v0) && t7 < v1)
                goto out;
            if (!(v0 < v1))
                goto out;
            best = f26;
            u32 nd = pp_ld_u32(0x801407F4u) + (u32)v0 * 6u;
            do {
                f32 d = dist3(nd, x, y, z);
                if (d < best) { best = d; pp_st_s32(p80, a3); }
                a3++;
                nd += 6u;
            } while (a3 < v1);
        }
    }
out:
    pp_st_u32(s2, pp_ld_u32(p84));
    pp_st_u32(s3, pp_ld_u32(p80));
}

PPRet pp_thunk_respawn_node_select(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    pp_respawn_node_select(a[0].v.i, a[1].v.i, a[2].v.i);
    return r;
}
const PPPortInfo pp_info_respawn_node_select = { "respawn_node_select", 0x800D348Cu, "iii", 'v', 32, pp_thunk_respawn_node_select, 'o' };
