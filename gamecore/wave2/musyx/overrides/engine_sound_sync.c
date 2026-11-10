/* gamecore/wave2/musyx/overrides/engine_sound_sync.c — HAND decompilation (wave 2, batch musyx).
 *   function : engine_sound_sync   ROM addr 0x80098AE4   size 1236
 *   why      : the only candidate (work/game/entity/engine_sound_sync/base.c) is an empty stub.
 *              No parameters. Under the queue at 0x80142728 it walks the 3D sound-emitter list
 *              (*0x801461F0): emitters whose voice finished are released (audio_effect_setup,
 *              IPA register param s0); for live ones it sums, over every listener (*0x80146190),
 *              a distance falloff gain and the emitter direction projected on the listener's
 *              right (cross of its two basis vectors) and forward axes, clamps gain to [0,1] and
 *              the two pans to [-1,1], and hands them to entity_transform_calc in IPA float
 *              registers f22/f24/f26/f28. Written against the disassembly; single-precision
 *              operation order follows the ROM (mul.s/add.s/sub.s/div.s sequence).
 *   callees  : osRecvMesg, func_80091BA8, entity_state_check 0x800987E8, audio_effect_setup
 *              0x80095800 (IPA s0), func_80098A54 (normalise, returns length in f0),
 *              entity_transform_calc 0x80091CA4 (IPA a0,f22,f24,f26,f28), 0x800075E0.
 */
#include "pp_rt.h"

/* hand decompiled, not mechanically ported (marker for the mutation pass, tools/port/mutgate_w2.py body()) */
void pp_engine_sound_sync(void)
{
    PP_FRAME(fp, 0x178);
    const u32 S5 = 0x80146188u;
    const f32 zero = 0.0f, one = 1.0f;
    u32 s4;
    pp_call_i(0x80007270u, "iii", "osRecvMesg", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(1));
    s4 = pp_ld_u32(0x801461F0u);
    while (s4) {
        u32 next = pp_ld_u32(s4);
        u32 v0 = pp_call_i(0x80091BA8u, "i", "func_80091BA8", 1, pp_ai(pp_ld_u32(s4 + 0x28)));
        u32 s0 = v0;
        if (pp_ld_u32(v0 + 0x10) == 2 && pp_ld_u8(v0 + 0x1A) == 0 && pp_ld_s8(v0 + 0x19) == 0 &&
            pp_call_i(0x800987E8u, "i", "entity_state_check", 1, pp_ai(pp_ld_u32(v0 + 0x3C))) == 0) {
            pp_call_v(0x80095800u, "i", "audio_effect_setup", 1, pp_ai(s0));     /* s0 = v0 */
            s4 = next;
            continue;
        }
        if (pp_ld_s8(s0 + 0x18) != 0) { s4 = next; continue; }
        {
            f32 f20 = zero, f22 = zero, f24 = zero, gain, pan1, pan2;
            f32 f28 = pp_ld_f32(s4 + 0x24);
            u32 a1 = fp + 0xE8, a2 = fp + 0xC0, a3 = fp + 0xD4;    /* s2 / s1 / s3 arrays */
            u32 p2 = a1, p1 = a2, p3 = a3, d = fp + 0x130;
            s32 i, n;
            s0 = pp_ld_u32(S5 + 8);
            while (s0) {
                f32 dist, m0x, m0y, m0z, m1x, m1y, m1z, cx, cy, cz, dx, dy, dz, P, R, f14, f2, f0;
                pp_st_f32(d + 0, pp_ld_f32(s4 + 0xC) - pp_ld_f32(s0 + 0xC));
                pp_st_f32(d + 4, pp_ld_f32(s4 + 0x10) - pp_ld_f32(s0 + 0x10));
                pp_st_f32(d + 8, pp_ld_f32(s4 + 0x14) - pp_ld_f32(s0 + 0x14));
                dist = pp_call_f(0x80098A54u, "i", "func_80098A54", 1, pp_ai(d));
                m0x = pp_ld_f32(s0 + 0x24); m0y = pp_ld_f32(s0 + 0x28); m0z = pp_ld_f32(s0 + 0x2C);
                m1x = pp_ld_f32(s0 + 0x30); m1y = pp_ld_f32(s0 + 0x34); m1z = pp_ld_f32(s0 + 0x38);
                cx = m1y * m0z - m0y * m1z;
                cy = m1z * m0x - m0z * m1x;
                cz = m1x * m0y - m0x * m1y;
                dx = pp_ld_f32(d + 0); dy = pp_ld_f32(d + 4); dz = pp_ld_f32(d + 8);
                P = dz * cz + (cx * dx + cy * dy);
                (void)(dz * m1z + (m1x * dx + m1y * dy));        /* computed into a dead slot */
                R = dz * m0z + (m0x * dx + m0y * dy);
                pp_st_f32(p2, P);
                pp_st_f32(p3, R);
                f14 = pp_ld_f32(s4 + 0x18);
                if (zero < f14) {
                    f32 f4 = dist / f14;
                    f32 f12 = pp_ld_f32(s4 + 0x1C);
                    pp_st_f32(p1, f12 - (f12 - pp_ld_f32(s4 + 0x20)) * f4);
                    f2 = pp_ld_f32(p1);
                    if (f2 < zero) { pp_st_f32(p1, zero); f2 = pp_ld_f32(p1); }
                } else {
                    pp_st_f32(p1, pp_ld_f32(s4 + 0x1C));
                    f2 = pp_ld_f32(p1);
                }
                f0 = pp_ld_f32(p2);
                p2 += 4; p3 += 4; p1 += 4;
                f20 = f20 + f2;
                pp_st_f32(p2 - 4, f0 - f0 * f2);
                s0 = pp_ld_u32(s0);
            }
            if (f20 < zero) gain = zero;
            else gain = (one < f20) ? one : f20;
            n = pp_ld_s32(S5 + 4);
            for (i = 0; i < n; i++) {
                f32 f0;
                if (f20 == zero) continue;
                f0 = pp_ld_f32(a2 + 4 * i) / f20;
                f22 = f22 + pp_ld_f32(a1 + 4 * i) * f0;
                f24 = f24 + pp_ld_f32(a3 + 4 * i) * f0;
            }
            if (f22 < -one) pan1 = -one; else pan1 = (one < f22) ? one : f22;
            if (f24 < -one) pan2 = -one; else pan2 = (one < f24) ? one : f24;
            pp_call_v(0x80091CA4u, "iffff", "entity_transform_calc", 5, pp_ai(pp_ld_u32(s4 + 0x28)),
                      pp_af(gain), pp_af(pan1), pp_af(pan2), pp_af(f28));
        }
        s4 = next;
    }
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x80142728u), pp_ai(0), pp_ai(0));
}

PPRet pp_thunk_engine_sound_sync(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_engine_sound_sync();
    return r;
}
const PPPortInfo pp_info_engine_sound_sync = { "engine_sound_sync", 0x80098AE4u, "", 'v', 32, pp_thunk_engine_sound_sync, 'o' };
