/*
 * sound_emitters_spatialize — updates gain and pans of the positioned sound emitters
 * against every listener.
 *
 * Under the audio lock (0x80142728) it walks the emitter list at *0x801461F0.
 * An emitter whose sound entity is kind 2 and no longer has an active voice is
 * released with snd_node_free. Emitters whose sound entity has its
 * +0x18 flag clear are updated: for each listener (list *0x80146190, position at
 * +0xC, two basis vectors at +0x24 and +0x30) the direction to the emitter is
 * normalised and projected on the listener's right (cross of the two basis
 * vectors) and forward axes. The listener's gain is the emitter's near gain
 * falling linearly to its far gain over its range (never below 0), and the
 * listener contributions are weighted by gain. The summed gain is clamped to
 * 0..1 and the two pans to -1..1 and sent with snd_params_set.
 *
 * ROM: 0x80098AE4 (1236 bytes)
 */
#include "pp_rt.h"
#include "state.h"
#include "rom_calls.h"
#include "records.h"

void pp_sound_emitters_spatialize(void)
{
    PP_FRAME(fp, 0x178);
    const u32 S5 = 0x80146188u;
    const f32 zero = 0.0f, one = 1.0f;
    u32 s4;
    rom_osRecvMesg(0x80142728u, 0, 1);
    s4 = LD(voice_entity_active_list.head);
    while (s4) {
        u32 next = LDR(heap_800C84FC_2816, s4, next);
        u32 v0 = snd_handle_lookup(LDR(heap_800C84FC_2816, s4, tag));
        u32 s0 = v0;
        if (pp_ld_u32(v0 + 0x10) == 2 && LDR(heap_800992AC_5440, v0, msg_count) == 0 && LDR(heap_800992AC_5440, v0, looped) == 0 &&
            voice_is_active(pp_ld_u32(v0 + 0x3C)) == 0) {
            snd_node_free(s0);     /* s0 = v0 */
            s4 = next;
            continue;
        }
        if (pp_ld_s8(s0 + 0x18) != 0) { s4 = next; continue; }
        {
            f32 f20 = zero, f22 = zero, f24 = zero, gain, pan1, pan2;
            f32 f28 = LDR(heap_800C84FC_2816, s4, f36);
            u32 a1 = fp + 0xE8, a2 = fp + 0xC0, a3 = fp + 0xD4;    /* s2 / s1 / s3 arrays */
            u32 p2 = a1, p1 = a2, p3 = a3, d = fp + 0x130;
            s32 i, n;
            s0 = LD(snd_listener_list.head);
            while (s0) {
                f32 dist, m0x, m0y, m0z, m1x, m1y, m1z, cx, cy, cz, dx, dy, dz, P, R, f14, f2, f0;
                pp_st_f32(d + 0, LDR(heap_800C84FC_2816, s4, x_c) - pp_ld_f32(s0 + 0xC));
                pp_st_f32(d + 4, LDR(heap_800C84FC_2816, s4, y_10) - pp_ld_f32(s0 + 0x10));
                pp_st_f32(d + 8, LDR(heap_800C84FC_2816, s4, z) - pp_ld_f32(s0 + 0x14));
                dist = vec3_normalize_safe(d);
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
                f14 = LDR(heap_800C84FC_2816, s4, volume);
                if (zero < f14) {
                    f32 f4 = dist / f14;
                    f32 f12 = LDR(heap_800C84FC_2816, s4, x_1c);
                    pp_st_f32(p1, f12 - (f12 - LDR(heap_800C84FC_2816, s4, y_20)) * f4);
                    f2 = pp_ld_f32(p1);
                    if (f2 < zero) { pp_st_f32(p1, zero); f2 = pp_ld_f32(p1); }
                } else {
                    pp_st_f32(p1, LDR(heap_800C84FC_2816, s4, x_1c));
                    f2 = pp_ld_f32(p1);
                }
                f0 = pp_ld_f32(p2);
                p2 += 4; p3 += 4; p1 += 4;
                f20 = f20 + f2;
                pp_st_f32(p2 - 4, f0 - f0 * f2);
                s0 = pp_ld_u32(s0);
            }
            if (f20 < zero) gain = zero;
            else gain = one < f20 ? one : f20;
            n = LD(snd_listener_list.count);
            for (i = 0; i < n; i++) {
                f32 f0;
                if (f20 == zero) continue;
                f0 = pp_ld_f32(a2 + 4 * i) / f20;
                f22 = f22 + pp_ld_f32(a1 + 4 * i) * f0;
                f24 = f24 + pp_ld_f32(a3 + 4 * i) * f0;
            }
            if (f22 < -one) pan1 = -one; else pan1 = one < f22 ? one : f22;
            if (f24 < -one) pan2 = -one; else pan2 = one < f24 ? one : f24;
            snd_params_set(LDR(heap_800C84FC_2816, s4, tag), gain, pan1, pan2, f28);
        }
        s4 = next;
    }
    rom_osSendMesg(0x80142728u, 0, 0);
}

PPRet pp_thunk_sound_emitters_spatialize(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r); (void)a;
    pp_sound_emitters_spatialize();
    return r;
}
const PPPortInfo pp_info_sound_emitters_spatialize = { "sound_emitters_spatialize", 0x80098AE4u, "", 'v', 32, pp_thunk_sound_emitters_spatialize, 'o' };
