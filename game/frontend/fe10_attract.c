/*
 * fe10_attract — the keyframe animation task of animated scene objects.
 *
 * anim_object_update (0x800C0AC0) is the per-object task reached on the title and attract state (8) through the object task list; it is word +0xC of the 0x30-byte object type records at 0x80117530 + 0x30 * type. It advances the
 * object's animation state each frame by the frame time (0x8002EB94): it steps through the keys of the animation (each key has a position, spin axis, scale, rotation, speed and duration, plus flags for stopping, reversing and sounds),
 * interpolates the key's scale, position step and rotation, handles backward and forward play and the linked animation, advances frame-animated types, and updates the object's matrix and position. att_rot (0x800C00E0)
 * applies the rotation of a key and att_pos (0x800C04CC) the position step, rounding each component to 1/32.
 *
 * ROM: 0x800C0AC0 (2876 bytes)  anim_object_update
 * ROM: 0x800C00E0 (436 bytes)  att_rot
 * ROM: 0x800C04CC (860 bytes)  att_pos
 */
#include "runtime/pp_rt.h"
#include <string.h>
#include <math.h>
#include "rom_calls.h"
#include "state.h"
#include "records.h"

#define CI(addr, sig, lbl, n, ...) pp_call_i(addr, sig, lbl, n, ##__VA_ARGS__)
#define CV(addr, sig, lbl, n, ...) pp_call_v(addr, sig, lbl, n, ##__VA_ARGS__)
#define A pp_ai

#define FT       0x8002EB94u          /* f32 frame time */
#define KEY(d, i) (pp_ld_u32((d) + 0x1C) + (u32)(s32)(i) * 0x44u)

/* the colour word w of slot (s16 E+0xE) into 0x8012E714 + 0x44 * slot */
static void colour(u32 e, u32 w)
{
    u16 v = pp_ld_u16(w);
    s32 slot = pp_ld_s16(e + 0xE);
    ST(models, slot, id, v);
}

/* the state s turned around: from flag `from` to `to`, time mirrored on its key */
static void turn(u32 st, u32 d, u32 from, u32 to)
{
    u16 f = LDR(heap_800B2DF8_1536, st, mode);
    s32 k = LDR(heap_800B2DF8_1536, st, idx);
    STR(heap_800B2DF8_1536, st, mode, (u16)(f & ~from));
    STR(heap_800B2DF8_1536, st, mode, (u16)((f & ~from) | to));
    f32 dur = pp_ld_f32(KEY(d, k) + 0x38);
    STR(heap_800B2DF8_1536, st, t, dur - LDR(heap_800B2DF8_1536, st, t));
}

/* the D control flags (D flag 0x40 set); returns 1 when the function is done */
static int att_ctrl(u32 e, u32 st, u32 d)
{
    u32 f = pp_ld_u32(d + 0x10);
    if (f & 0x4000) {
        if (!(f & 0x200)) {
            if (f & 0x400) return 0;
            if (LDR(heap_800B2DF8_1536, st, mode) & 4) {
                turn(st, d, 4, 8);
                f = pp_ld_u32(d + 0x10);
            }
            if (f & 0x100) {
                anim_object_sound_start_a(e);
                f = pp_ld_u32(d + 0x10);
            }
            pp_st_u32(d + 0x10, f & 0xFFFFFEFFu);
            return 0;
        }
        if (f & 0x400) {
            pp_st_u32(d + 0x10, f & 0xFFFFFAFFu);
            anim_object_sound_start_a(e);
            f = pp_ld_u32(d + 0x10);
        }
        pp_st_u32(d + 0x10, f & 0xFFFFFDFFu);
        return 0;
    }
    if ((f & 0x2000) && (f & 0x100000)) {
        u32 d2 = pp_ld_u32(d + 0x18);
        if (pp_ld_u32(d2 + 0x10) & 0x100) {
            u32 g = f & 0xFFEFFFFFu;
            pp_st_u32(d + 0x10, g);
            g |= 0x200400u;
            pp_st_u32(d + 0x10, g);
            if (!(g & 0x8000)) colour(e, 0x80142A7Au);
            anim_object_sound_start_b(e);
            return 1;
        }
    }
    if (!(f & 0x400)) return 0;
    if (!(f & 0x200)) return 0;
    u32 d2 = pp_ld_u32(d + 0x18);
    u32 v = pp_ld_u32(d2 + 0x10);
    if (v & 0x100) {
        pp_st_u32(d2 + 0x10, v & 0xFFFFFEFFu);
        f = pp_ld_u32(d + 0x10);
    } else if (f & 0x1000) {
        u32 s2 = pp_ld_u32(d2 + 0x20);
        if (pp_ld_u16(s2 + 0xE) & 8) turn(s2, d2, 8, 4);
        else turn(s2, d2, 4, 8);
        f = pp_ld_u32(d + 0x10);
    }
    f &= 0xFFFFF8FFu;
    pp_st_u32(d + 0x10, f);
    if (f & 0x1000) {
        if (f & 0x200000) {
            f &= 0xFFDFFFFFu;
            pp_st_u32(d + 0x10, f);
            f |= 0x100000u;
            pp_st_u32(d + 0x10, f);
            if (!(f & 0x8000)) colour(e, 0x80142A78u);
            anim_object_sound_start_a(e);
        } else {
            f &= 0xFFEFFFFFu;
            pp_st_u32(d + 0x10, f);
            f |= 0x200000u;
            pp_st_u32(d + 0x10, f);
            if (!(f & 0x8000)) colour(e, 0x80142A7Au);
            anim_object_sound_start_b(e);
        }
    } else if (f & 0x200000) {
        f &= 0xFFDFFFFFu;
        pp_st_u32(d + 0x10, f);
        f |= 0x100000u;
        pp_st_u32(d + 0x10, f);
        if (!(f & 0x8000)) colour(e, 0x80142A78u);
        anim_object_sound_start_a(e);
    }
    return 0;
}

/* the key sound on D flag 0x20 */
static void att_sound(u32 d)
{
    if (pp_ld_u32(d + 0x10) & 0x20)
        movcoll_restore_tag((s32)pp_ld_s16(d + 0x16));
}

/* the key steps of one frame; returns the current key's record */
static u32 att_keys(u32 e, u32 st, u32 d)
{
    pp_st_f32(st + 4, pp_ld_f32(st + 4) + LD(tick_dt));
    s32 k = pp_ld_s16(st + 0xC);
    int stop = 0;
    u32 kr = KEY(d, k);
    f32 t = pp_ld_f32(st + 4);
    for (;;) {
        f32 dur = LDR(heap_80097798_1194272, kr, duration);
        if (!(dur <= t)) break;
        u16 sf = pp_ld_u16(st + 0xE);
        pp_st_f32(st + 4, t - dur);
        if (sf & 8) {
            if (k != 0) {
                pp_st_s16(st + 0xC, (s16)(k - 1));
            } else {
                u32 f = pp_ld_u32(d + 0x10);
                if (f & 0x4000) {
                    anim_path_reset(0, e);
                    stop = 1;
                    anim_object_sound_start_b(e);
                } else {
                    pp_st_u16(st + 0xE, (u16)(sf & 0xFFF7));
                    pp_st_u16(st + 0xE, (u16)((sf & 0xFFF7) | 4));
                    if (pp_ld_u32(d + 0x10) & 0x80) {
                        pp_st_u32(d + 0x10, pp_ld_u32(d + 0x10) | 0x100);
                        stop = 1;
                        pp_st_f32(st + 4, 0.0f);
                    }
                }
                att_sound(d);
            }
        } else if (pp_ld_s16(d + 0x14) == k + 1) {
            if (pp_ld_u32(d + 0x10) & 0x80) {
                pp_st_u16(st + 0xE, (u16)(sf & 0xFFFB));
                pp_st_u16(st + 0xE, (u16)((sf & 0xFFFB) | 8));
                pp_st_s16(st + 0xC, (s16)(k - 1));
            } else {
                pp_st_s16(st + 0xC, 0);
                att_sound(d);
            }
        } else {
            pp_st_s16(st + 0xC, (s16)(k + 1));
            k = pp_ld_s16(st + 0xC);
            if (pp_ld_u32(KEY(d, k) + 0x40) & 0x40) {
                stop = 1;
                pp_st_u32(d + 0x10, pp_ld_u32(d + 0x10) | 0x100);
                pp_st_f32(st + 4, 0.0f);
            } else if (pp_ld_s16(d + 0x14) == k + 1) {
                u32 f = pp_ld_u32(d + 0x10);
                if (f & 1) {
                    u16 s = pp_ld_u16(st + 0xE);
                    pp_st_u16(st + 0xE, (u16)(s & 0xFFFB));
                    pp_st_u16(st + 0xE, (u16)((s & 0xFFFB) | 8));
                    pp_st_s16(st + 0xC, (s16)(k - 1));
                } else if (f & 0x4000) {
                    u16 s = pp_ld_u16(st + 0xE);
                    pp_st_u16(st + 0xE, (u16)(s & 0xFFFB));
                    pp_st_u16(st + 0xE, (u16)((s & 0xFFFB) | 8));
                    pp_st_s16(st + 0xC, (s16)(k - 1));
                    pp_st_f32(st + 4, 0.0f);
                    pp_st_u32(d + 0x10, pp_ld_u32(d + 0x10) | 0x100);
                } else if (!(f & 2)) {
                    anim_path_reset(0, e);
                    att_sound(d);
                }
            }
        }
        k = pp_ld_s16(st + 0xC);
        kr = KEY(d, k);
        if (stop) break;
        t = pp_ld_f32(st + 4);
    }
    return kr;
}

/* 0x800C00E0: the rotation step (E in s1) */
void att_rot(u32 e)
{
    PP_FRAME_ROM(fp, 0x60);
    u32 st = pp_ld_u32(e + 0x6C);
    u32 m = e + 0x14;
    s32 k = pp_ld_s16(st + 0xC);
    u32 d = pp_ld_u32(st);
    u32 keys = pp_ld_u32(d + 0x1C);
    u32 kr = keys + (u32)k * 0x44u;
    int whole = (pp_ld_u32(kr + 0x40) & 0x20) != 0;
    f32 t = 0.0f, dur = 0.0f;
    if (!whole) {
        if (pp_ld_u16(st + 0xE) & 8) {
            dur = pp_ld_f32(kr + 0x38);
            t = dur - pp_ld_f32(st + 4);
        } else {
            t = pp_ld_f32(st + 4);
            dur = pp_ld_f32(kr + 0x38);
        }
        whole = dur == 0.0f;
    }
    if (whole) {
        quat_to_mat3(m, kr + 0x24, 1);
    } else {
        s32 n = k + 1;
        if (!(n < pp_ld_s16(d + 0x14)) && (pp_ld_u32(d + 0x10) & 2)) n = 0;
        u32 out = fp + 0x50;
        quat_slerp(t / dur, kr + 0x24, keys + (u32)n * 0x44u + 0x24, out);
        quat_to_mat3(m, out, 1);
    }
    if (!(pp_ld_u32(d + 0x10) & 0x20)) return;
    int near = 1;
    if (LD(g_game_mode) == 5) {
        u32 c = 0x80152818u;
        f32 dx = LDR(Car_x, e, m2) - pp_ld_f32(c + 8);
        pp_st_f32(fp + 0x44, dx);
        f32 dy = LDR(Car_x, e, m3) - pp_ld_f32(c + 0xC);
        pp_st_f32(fp + 0x48, dy);
        f32 dz = LDR(Car_x, e, m4) - pp_ld_f32(c + 0x10);
        f32 xy = dx * dx + dy * dy;
        pp_st_f32(fp + 0x4C, dz);
        f32 r2 = dz * dz + xy;
        if (LD(sfxdist2_a) < r2) near = 0;
    }
    if (near)
        movcoll_rotate((s32)pp_ld_s16(d + 0x16), e + 0x38, st + 0x24, m);
}

/* 0x800C04CC: the position step (E in a3) */
void att_pos(u32 e)
{
    PP_FRAME_ROM(fp, 0x80);
    u32 st = pp_ld_u32(e + 0x6C);
    s32 k = pp_ld_s16(st + 0xC);
    u32 d = pp_ld_u32(st);
    s32 cnt = LDR(heap_80097798_1194272, d, count);
    u32 keys = LDR(heap_80097798_1194272, d, keys);
    u32 kr = keys + (u32)k * 0x44u;
    if (!(k < cnt - 1)) {
        u32 f = pp_ld_u32(d + 0x10);
        if (!(f & 2) && (f & 0x80)) return;
    }
    f32 sp, t, dur;
    if (LDR(heap_80097798_1194272, kr, key_flags) & 0x10000008u) {
        if (pp_ld_u16(st + 0xE) & 8) { dur = LDR(heap_80097798_1194272, kr, duration); t = dur - pp_ld_f32(st + 4); }
        else { t = pp_ld_f32(st + 4); dur = LDR(heap_80097798_1194272, kr, duration); }
        sp = pp_ld_f32(kr + 0x34) * (t / dur);
    } else {
        s32 n = k + 1;
        if (!(n < cnt) && (pp_ld_u32(d + 0x10) & 2)) n = 0;
        f32 v0 = LDR(heap_80097798_1194272, kr, start_value);
        f32 v1 = pp_ld_f32(keys + (u32)n * 0x44u + 0x3C);
        f32 dv = v1 - v0;
        if (pp_ld_u16(st + 0xE) & 8) { dur = LDR(heap_80097798_1194272, kr, duration); t = dur - pp_ld_f32(st + 4); }
        else { t = pp_ld_f32(st + 4); dur = LDR(heap_80097798_1194272, kr, duration); }
        f32 acc = t * t * dv / (dur * 2.0f);
        if (v1 < v0) sp = v0 * t + acc;
        else sp = v0 * t + acc;
    }
    u32 w = fp + 0x74;
    pp_st_f32(w, pp_ld_f32(kr + 0xC));
    pp_st_f32(w + 4, pp_ld_f32(kr + 0x10));
    pp_st_f32(w + 8, pp_ld_f32(kr + 0x14));
    pp_st_f32(st + 0x18, LDR(Car_x, e, m2));
    pp_st_f32(st + 0x1C, LDR(Car_x, e, m3));
    pp_st_f32(st + 0x20, LDR(Car_x, e, m4));
    f32 a = pp_ld_f32(w) * sp, b = pp_ld_f32(w + 4) * sp;
    pp_st_f32(w, a);
    pp_st_f32(w + 4, b);
    pp_st_f32(w + 8, pp_ld_f32(w + 8) * sp);
    for (u32 i = 0; i < 3; i++)
        pp_st_f32(w + 4 * i, (f32)pp_f2i_s32(pp_ld_f32(w + 4 * i) * 32.0f) * 0.03125f);
    STR(Car_x, e, m2, pp_ld_f32(w) + pp_ld_f32(kr));
    STR(Car_x, e, m3, pp_ld_f32(w + 4) + pp_ld_f32(kr + 4));
    STR(Car_x, e, m4, pp_ld_f32(w + 8) + pp_ld_f32(kr + 8));
    pp_st_f32(w, LDR(Car_x, e, m2) - pp_ld_f32(st + 0x18));
    pp_st_f32(w + 4, LDR(Car_x, e, m3) - pp_ld_f32(st + 0x1C));
    pp_st_f32(w + 8, LDR(Car_x, e, m4) - pp_ld_f32(st + 0x20));
    f32 x = pp_ld_f32(w), y = pp_ld_f32(w + 4), z = pp_ld_f32(w + 8);
    f32 r = sqrtf(z * z + (x * x + y * y));
    pp_st_f32(st + 0x10, r / LD(tick_dt));
    if (!(pp_ld_u32(d + 0x10) & 0x20)) return;
    int near = 1;
    if (LD(g_game_mode) == 5) {
        u32 c = 0x80152818u;
        f32 dx = LDR(Car_x, e, m2) - pp_ld_f32(c + 8);
        pp_st_f32(fp + 0x68, dx);
        f32 dy = LDR(Car_x, e, m3) - pp_ld_f32(c + 0xC);
        pp_st_f32(fp + 0x6C, dy);
        f32 dz = LDR(Car_x, e, m4) - pp_ld_f32(c + 0x10);
        f32 xy = dx * dx + dy * dy;
        pp_st_f32(fp + 0x70, dz);
        f32 r2 = dz * dz + xy;
        if (LD(sfxdist2_b) < r2) near = 0;
    }
    if (near)
        movcoll_translate((s32)LDR(heap_80097798_1194272, d, id), w);
}

/* 0x800C0AC0: the animation task (task, a1) */
void anim_object_update(u32 task, u32 a1)
{
    PP_FRAME_ROM(fp, 0xF8);
    pp_st_u32(fp + 0xF8, task);
    pp_st_u32(fp + 0xFC, a1);
    pp_st_u8(fp + 0xCF, 0);
    if ((s16)a1 == 0) {
        effect_node_free(task, 1);
        return;
    }
    u32 gs = LD(g_gstate);
    if (!(gs & 0x7C0000u) && !(gs & 8)) return;
    if (pp_ld_u32(0x801170FCu) != 0) return;
    u32 e = pp_ld_u32(task + 0xC);
    pp_st_u32(fp + 0xF4, e);
    u32 st = pp_ld_u32(e + 0x6C);
    u32 d = pp_ld_u32(st);
    if ((pp_ld_u32(d + 0x10) & 0x40) && att_ctrl(e, st, d)) return;
    if (pp_ld_u32(d + 0x10) & 0x100) return;
    u32 kr = att_keys(e, st, d);
    u32 kf = LDR(heap_80097798_1194272, kr, key_flags);
    if (!(kf & 2)) {
        rom_att_pos(e);
        pp_st_u8(fp + 0xCF, 1);
        kf = pp_ld_u32(KEY(d, pp_ld_s16(st + 0xC)) + 0x40);
    }
    if (!(kf & 0x10) || !(kf & 4)) {
        pp_st_u8(fp + 0xCF, 1);
        rom_att_rot(e);
    }
    if (pp_ld_s8(fp + 0xCF) != 0) {
        if (pp_ld_u32(d + 0x10) & 0x100) anim_object_sound_start_b(e);
        else anim_object_sound_update(e);
    } else {
        anim_object_sound_start_b(e);
    }
    u32 ty = 0x80117530u + (u32)(s32)pp_ld_s16(e + 0x10) * 0x30u;
    if (pp_ld_s16(ty + 0x14) != -1) {
        f32 tm = pp_ld_f32(task + 0x10) - LD(tick_dt);
        pp_st_f32(task + 0x10, tm);
        if (!(tm <= 0.0f)) return;
        s32 snd = pp_ld_s16(ty + 0x14);
        if (snd == 0x169) pp_st_f32(task + 0x10, 0.25f);
        else if (snd == 0x16D) pp_st_f32(task + 0x10, LD(textimer_b));
        s32 c = pp_ld_s16(task + 4) + 1;          /* not truncated: compared as the register */
        pp_st_s16(task + 4, (s16)c);
        if (!(c < pp_ld_s16(e + 0x5A))) { pp_st_s16(task + 4, 0); c = 0; }
        s32 fr = (s16)(pp_ld_s16(e + 0x58) + c);
        if (fr != pp_ld_s16(e + 0x50)) {
            u16 cw = LD(texframes, fr, tex_id);
            if (!(pp_ld_u32(d + 0x10) & 0x8000))
                ST(models, pp_ld_s16(e + 0xE), id, cw);
            pp_st_s16(e + 0x50, (s16)fr);
        }
    }
    if (pp_ld_s16(ty + 0x10) == 4) {
        u32 v = fp + 0xC0;
        for (u32 i = 0; i < 3; i++) {
            f32 s = pp_ld_f32(st + 0x10);
            f32 ax = pp_ld_f32(KEY(d, pp_ld_s16(st + 0xC)) + 0xC + 4 * i);
            if (pp_ld_u16(st + 0xE) & 8) pp_st_f32(v + 4 * i, ax * -s);
            else pp_st_f32(v + 4 * i, ax * s);
        }
        movcoll_body_set((s32)LDR(Car_x, e, index), v, e + 0x38, e + 0x14);
    }
    s32 k = pp_ld_s16(st + 0xC);
    kr = KEY(d, k);
    if (!(LDR(heap_80097798_1194272, kr, key_flags) & 0x10)) {
        s32 n = k + 1;
        if (!(n < pp_ld_s16(d + 0x14))) n = 0;
        f32 t, dur;
        if (pp_ld_u16(st + 0xE) & 8) { dur = LDR(heap_80097798_1194272, kr, duration); t = dur - pp_ld_f32(st + 4); }
        else { t = pp_ld_f32(st + 4); dur = LDR(heap_80097798_1194272, kr, duration); }
        f32 q = t / dur;
        u32 sc = fp + 0xB4;
        for (u32 i = 0; i < 3; i++) {
            u32 cur = KEY(d, pp_ld_s16(st + 0xC)) + 0x18 + 4 * i;
            f32 a = pp_ld_f32(cur);
            f32 b = pp_ld_f32(pp_ld_u32(d + 0x1C) + (u32)n * 0x44u + 0x18 + 4 * i);
            pp_st_f32(sc + 4 * i, (b - a) * q + a);
        }
        for (u32 j = 0; j < 3; j++) {
            u32 c0 = e + 4 * j;
            pp_st_f32(c0 + 0x14, pp_ld_f32(c0 + 0x14) * pp_ld_f32(sc));
            pp_st_f32(c0 + 0x20, pp_ld_f32(c0 + 0x20) * pp_ld_f32(sc + 4));
            pp_st_f32(c0 + 0x2C, pp_ld_f32(c0 + 0x2C) * pp_ld_f32(sc + 8));
        }
    }
    if (LDR(Car_x, e, node_flags) & 2) return;
    if (!(pp_ld_u32(d + 0x10) & 0x8000))
        scene_node_free((s32)pp_ld_s16(e + 0xE), 0, 0);
    pool_node_remove(0x80143FC8u, e);
    effect_node_free(pp_ld_u32(fp + 0xF8), 1);
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_att(const PPArg *a) { RET0; anim_object_update(a[0].v.i, a[1].v.i); return r; }
static PPRet t_att_rot(const PPArg *a) { RET0; att_rot(a[0].v.i); return r; }
static PPRet t_att_pos(const PPArg *a) { RET0; att_pos(a[0].v.i); return r; }
static const PPPortInfo at_800C0AC0 = { "anim_object_update", 0x800C0AC0u, "ii", 'v', 32, t_att, 'h' };
static const PPPortInfo at_800C00E0 = { "att_rot", 0x800C00E0u, "i", 'v', 32, t_att_rot, 'h' };
static const PPPortInfo at_800C04CC = { "att_pos", 0x800C04CCu, "i", 'v', 32, t_att_pos, 'h' };
/* The one port of these three addresses. An earlier duplicate that truncated the next frame to 16 bits (-0x8000) failed 6 attract cases
 * (frame-animated objects with task frame counter and frame count 0x7FFF):
 * the ROM computes the next frame t9 + 1 as 32 bits (0x8000) and compares it with slt, so it resets the counter
 * and leaves the colour table 0x8012E714 + 0x44 * slot alone; the truncating version kept counting and wrote the colour table
 * (0x80130EA8: ROM 0x30, the other 0x00). */
const PPPortInfo *const fe10_attract_entries[] = { &at_800C0AC0, &at_800C00E0, &at_800C04CC, NULL };
