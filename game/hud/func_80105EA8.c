/* wave-2 hand port (gamecore/wave2/world/overrides).
 *   function : func_80105EA8   ROM addr : 0x80105EA8   size: 2508 bytes
 *   source   : hand-decompiled from the ROM disassembly; the registered-heads skeleton
 *              (cloud/work/registered-heads/seeds/func_80105EA8/group.c) has the right
 *              outline but wrong strides/offsets (player byte from a constant address,
 *              missing printf stack arguments, swapped 0x80118E20/24 stores).
 * Finish-screen HUD task handler (descriptor entries at 0x8011591C etc.; arg = task
 * record, unused; returns 1). Counts finished players (+0xEF of the 0x3B8-byte race
 * records at 0x80152818, indexed by player record +0x7C6) and whether the local
 * team (0x80152734) is present; when all of >= 2 players finished, draws the centre
 * banner (box via ambient_sound_set, cached in 0x80154360). Then for each finished
 * player draws its result panel at the per-player anchor (0x80115F28 table), with the
 * text by game mode 0x8014A110: 4 = score line, 5 = time "m:ss.mmm" or a fixed
 * string, 6 = count, else position + best lap / time-or-team line. All text goes
 * through fcvt_wrapper (sprintf) into stack buffers and camera_auto_follow (draw). */
#include "pp_rt.h"

#define NPLAYERS 0x80151AD0u
#define PREC     0x8014A250u      /* player records, 0x808 bytes */
#define STRTAB   0x8017A4E4u      /* -> language string table */

/* IDO float -> unsigned under round-to-zero (as emitted here): a valid cvt.w.s that
 * is negative gives 0xFFFFFFFF; an invalid one (>= 2^31 / NaN) retries biased by 2^31
 * and ORs the top bit (0xFFFFFFFF if still invalid). Hardware semantics; mipsi raises
 * no Invalid flag (gives 0x7FFFFFFF) - the two agree on every finite value < 2^31. */
static u32 w2_f2u(f32 f)
{
    if (!(f > -2147483649.0f && f < 2147483648.0f)) {
        f32 g = f - 2147483648.0f;
        if (!(g > -2147483649.0f && g < 2147483648.0f))
            return 0xFFFFFFFFu;
        return (u32)(s32)g | 0x80000000u;
    }
    s32 r = (s32)f;
    return r < 0 ? 0xFFFFFFFFu : (u32)r;
}
static u32 strtab(u32 off) { return pp_ld_u32(pp_ld_u32(STRTAB) + off); }

s32 pp_func_80105EA8(s32 arg0)
{
    PP_FRAME(fp, 0x190);
    (void)arg0;
    u32 s7 = fp + 0x104;
    s32 n = pp_ld_s16(NPLAYERS);
    s32 finished = 0, team = 0;
    if (n > 0) {
        u32 end = PREC + (u32)n * 0x808u;
        s32 local = pp_ld_s16(0x80152734u);
        u32 r = PREC;
        do {
            if (local == pp_ld_s8(r + 0x7E8))
                team = 1;
            s32 idx = pp_ld_s16(r + 0x7C6);
            r += 0x808u;
            if (pp_ld_s8(0x80152818u + (u32)idx * 952u + 0xEF) == 1)
                finished++;
        } while (r < end);
    }
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(0.0f));
    pp_st_u32(0x80118E20u, 1);
    pp_st_u32(0x80118E24u, 1);
    pp_call_i(0x80007270u, "iii", "func_80007270", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(1));
    pp_call_i(0x800B4200u, "i", "slot_state_setup", 1, pp_ai(10));
    pp_call_i(0x800075E0u, "iii", "func_800075E0", 3, pp_ai(0x801461D0u), pp_ai(0), pp_ai(0));

    n = pp_ld_s16(NPLAYERS);
    if (n >= 2 && finished == n && (pp_ld_s8(0x80142760u) == 0 || team != 0)) {
        if (pp_ld_u32(0x80154360u) == 0) {
            s32 v = (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
            s32 h = v / 2;
            pp_st_u32(0x80154360u, pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai(0x5B),
                                             pp_ai((u32)(0x6A - h)), pp_ai(0xE5), pp_ai((u32)(h + 0x72)),
                                             pp_ai(0xC0), pp_ai(0), pp_ai(0), pp_ai(1)));
        }
        pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(0x16));
        s32 me = pp_ld_s8(0x80143F54u);
        s32 t6 = pp_ld_s16(PREC + (u32)me * 0x808u + 0x7C6);
        if (pp_ld_s8(PREC + (u32)t6 * 0x808u + 0x7CC) == 1) {
            pp_call_v(0x800B4360u, "ii", "fcvt_wrapper", 2, pp_ai(s7), pp_ai(strtab(0x320)));
        } else {
            u32 lap = pp_ld_u32(0x80150B60u);
            if (lap != 0)
                pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(s7), pp_ai(strtab(0x324)),
                          pp_ai(lap + 1), pp_ai(PREC));
            else
                pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(s7), pp_ai(strtab(0x31C)),
                          pp_ai(pp_ld_u32(pp_ld_u32(0x8014A160u + (u32)me * 76u)) + 0x14), pp_ai(PREC));
        }
        pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai(0xA0), pp_ai(0x6E), pp_ai(0xA0), pp_ai(0x6E),
                  pp_ai((u32)-1), pp_ai(0), pp_ai(s7));
    }

    pp_call_v(0x800B74A0u, "i", "dispatch_handler", 1, pp_ai(1));
    n = pp_ld_s16(NPLAYERS);
    if (n > 0) {
        u32 r = PREC;
        s32 i = 0;
        do {
            if (pp_ld_s8(0x80142760u) != 0 && pp_ld_s16(0x80152734u) != pp_ld_s8(r + 0x7E8))
                goto next;
            if (pp_ld_s8(0x80152907u + (u32)(s32)pp_ld_s16(r + 0x7C6) * 952u) != 1)
                goto next;
            {
                u32 v0 = (u32)(n << 5) + (u32)i * 8u + 0x80115F28u;
                u32 slot = 0x80154350u + (u32)i * 4u;
                u32 s1 = 0x8014A118u + (u32)i * 76u;
                s32 x = pp_ld_s32(v0 - 0x20);
                s32 y = pp_ld_s32(v0 - 0x1C);
                if (n == 4 && i >= 2)
                    y += 12;
                if (pp_ld_u32(slot) == 0) {
                    u32 s0 = 0x80116148u + (u32)i * 8u;
                    s32 v = (s32)pp_call_i(0x800B3F50u, "", "object_bytes_sum_global", 0);
                    s32 h = (v * 3) / 2;
                    u32 box = pp_call_i(0x800B3B4Cu, "iiiiiiii", "ambient_sound_set", 8, pp_ai((u32)(x - 0x45)),
                                        pp_ai((u32)(y - h - 4)), pp_ai((u32)(x + 0x45)), pp_ai((u32)(h + y + 4)),
                                        pp_ai(0xC0), pp_ai(0), pp_ai((u32)(i * 16)), pp_ai(1));
                    pp_st_u32(slot, box);
                    pp_call_v(0x800DC794u, "iii", "tournament_unlock_check", 3, pp_ai(box), pp_ai(s0), pp_ai(s0 + 4));
                }
                s32 mode = pp_ld_s32(0x8014A110u);
                u32 name = pp_ld_u32(pp_ld_u32(s1 + 0x48)) + 0x14;
                if (mode == 4) {
                    pp_call_v(0x800B4360u, "iiiii", "fcvt_wrapper", 5, pp_ai(s7), pp_ai(0x80120DBCu), pp_ai(name),
                              pp_ai(pp_ld_u32(0x8015204Cu + (u32)i * 120u)), pp_ai(strtab(0x208)));
                } else if (mode == 5) {
                    if (pp_ld_u8(0x80144018u + (u32)i) != 1) {
                        pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(s7), pp_ai(0x80120DC8u), pp_ai(name),
                                  pp_ai(strtab(0x358)));
                    } else {
                        f32 t = pp_ld_f32(0x80152908u + (u32)pp_ld_u8(s1) * 952u);
                        u32 sec = w2_f2u(t);
                        u32 ms = w2_f2u(t * 1000.0f);
                        pp_call_v(0x800B4360u, "iiiiiii", "fcvt_wrapper", 7, pp_ai(s7), pp_ai(0x80120DD0u), pp_ai(name),
                                  pp_ai(strtab(0x340)), pp_ai((sec / 60u) % 100u), pp_ai(sec % 60u), pp_ai(ms % 1000u));
                    }
                } else if (mode == 6) {
                    pp_call_v(0x800B4360u, "iiiii", "fcvt_wrapper", 5, pp_ai(s7), pp_ai(0x80120DE4u), pp_ai(name),
                              pp_ai((u32)(s32)pp_ld_s8(0x80152BBBu + (u32)i * 952u)), pp_ai(strtab(0x208)));
                } else {
                    u32 rr = (u32)pp_ld_u8(s1) * 952u;
                    s32 pos = pp_ld_s8(0x80152906u + rr);
                    u32 ord = pp_ld_u32(pp_ld_u32(0x8017A4F0u) + (u32)pp_ld_u16(pp_ld_u32(0x8017A4ECu) + 0x6E) * 4u +
                                        (u32)pos * 4u);
                    pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(fp + 0xC8), pp_ai(strtab(0x318)),
                              pp_ai((u32)(pos + 1)), pp_ai(ord));
                    u32 t1 = pp_ld_u8(s1);
                    s32 tm = pp_ld_s8(0x8014AA38u + t1 * 0x808u);
                    s32 local = pp_ld_s16(0x80152734u);
                    if (local != tm) {
                        pp_call_v(0x800B4360u, "iiii", "fcvt_wrapper", 4, pp_ai(fp + 0xA8), pp_ai(strtab(0x33C)),
                                  pp_ai((u32)tm), pp_ai((u32)local));
                    } else {
                        f32 t = pp_ld_f32(0x80152908u + t1 * 952u);
                        u32 sec = w2_f2u(t);
                        u32 ms = w2_f2u(t * 1000.0f);
                        pp_call_v(0x800B4360u, "iiiiii", "fcvt_wrapper", 6, pp_ai(fp + 0xA8), pp_ai(0x80120DF0u),
                                  pp_ai(strtab(0x340)), pp_ai((sec / 60u) % 100u), pp_ai(sec % 60u), pp_ai(ms % 1000u));
                    }
                    pp_call_v(0x800B4360u, "iiiii", "fcvt_wrapper", 5, pp_ai(s7), pp_ai(0x80120E00u), pp_ai(name),
                              pp_ai(fp + 0xC8), pp_ai(fp + 0xA8));
                }
                pp_call_v(0x800BE078u, "iiiiiii", "camera_auto_follow", 7, pp_ai((u32)(s32)(s16)x), pp_ai((u32)(s32)(s16)y),
                          pp_ai(0xA0), pp_ai(0x6E), pp_ai((u32)-1), pp_ai(0), pp_ai(s7));
                n = pp_ld_s16(NPLAYERS);
            }
next:
            i++;
            r += 0x808u;
        } while (i < n);
    }
    pp_call_v(0x800B65B4u, "f", "render_helper", 1, pp_af(-1.0f));
    pp_st_u32(0x80118E24u, 3);
    pp_st_u32(0x80118E20u, 0);
    return 1;
}

PPRet pp_thunk_func_80105EA8(const PPArg *a)
{
    PPRet r; memset(&r, 0, sizeof r);
    r.i = (u32)pp_func_80105EA8((s32)a[0].v.i);
    return r;
}
const PPPortInfo pp_info_func_80105EA8 = { "func_80105EA8", 0x80105EA8u, "i", 'i', 32, pp_thunk_func_80105EA8, 'o' };
