/* gamecore/frontend/fe10_attract.c — main image: the keyframe-animation task
 * 0x800C0AC0 of animated scene objects (reached on the title / attract state 8
 * through the object task list) and its two statics 0x800C00E0 / 0x800C04CC,
 * hand-ported 1:1 from the ROM disassembly (tools/playable/mdis.py 0x800C0AC0
 * fn --dump dumps/load10/emu/menu.bin.gz), lane fedraw (docs/076 sec. 11).
 * Every ROM store and call is kept, in ROM order; every value is read from
 * the mirror (no ROM data compiled in). Registered (origin 'h') through
 * gamecore/ported/hand/fe10_adapters.c.
 *
 * Interface. 0x800C0AC0 (frame 0xF8) is the function word +0xC of the
 * 0x30-byte object-type records 0x80117530 + 0x30 * type; the object set-up
 * (0x8010E768) copies it into the task's +0x14, and the task walkers call it
 * as (task, 1) (0x800B0868) or (task, 0) (0x800B1F30). Task: +0x4 s16 frame
 * counter, +0xC the entity E, +0x10 f32 frame timer. a0 / a1 are saved in the
 * caller's home slots (sp+0xF8 / 0xFC); no return value.
 * E: +0xE s16 slot, +0x10 s16 type, +0x14..+0x34 3x3 matrix (columns of
 * 3 f32 at +0x14 / +0x20 / +0x2C), +0x38 position, +0x50 s16 shown frame,
 * +0x58 / +0x5A s16 first frame / frame count, +0x65 s8, +0x6C the animation
 * state S. S: +0 the animation D, +4 f32 time in the key, +0xC s16 key, +0xE
 * u16 flags (8 = running backward, 4 = forward), +0x10 f32 speed, +0x18 f32[3]
 * previous position, +0x24 rotation. D: +0x10 u32 flags, +0x14 s16 key count,
 * +0x16 s16 sound, +0x18 the linked animation D2, +0x1C keys (0x44 bytes:
 * +0 f32[3] position, +0xC f32[3] spin axis, +0x18 f32[3] scale, +0x24
 * rotation, +0x34 f32 speed, +0x38 f32 duration, +0x3C f32 speed, +0x40 u32
 * flags), +0x20 (D2) the state. The colour table 0x8012E714 + 0x44 * slot
 * (s16 at +0) gets the words 0x80142A78 / 0x80142A7A / 0x801427C0 [frame].
 *
 * Behaviour (0x800C0AC0):
 *   (s16) a1 == 0: 0x8009079C (task, 1), done. Not in a game state of
 *   0x7C0000 | 8, or s32 0x801170FC != 0: done.
 *   Control flags of D (bit 0x40): 0x4000 set: 0x200 clear: 0x400 -> skip;
 *   else S running forward (4) is turned backward (8) with the time mirrored
 *   (key duration - time); 0x100 -> 0x800BF394 (E, in s0); clear 0x100.
 *   0x200 set: 0x400 -> clear 0x500, 0x800BF394 (E); clear 0x200. 0x4000
 *   clear: 0x2000 with 0x100000 and D2 flag 0x100: flags & ~0x100000 |
 *   0x200400, the colour word 0x80142A7A unless 0x8000, 0x800BF1C8 (E, in
 *   s0), done. Else 0x400 with 0x200: D2's 0x100 cleared, or (0x1000) D2's
 *   state turned around (8 <-> 4, time mirrored); clear 0x700; then 0x1000:
 *   0x200000 -> & ~0x200000 | 0x100000, colour 0x80142A78, 0x800BF394 (E),
 *   else & ~0x100000 | 0x200000, colour 0x80142A7A, 0x800BF1C8 (E); without
 *   0x1000 a set 0x200000 -> the 0x100000 / 0x80142A78 / 0x800BF394 step.
 *   D flag 0x100 (stopped): done.
 *   Time += f32 0x8002EB94 (frame time). While time >= the key's duration:
 *   time -= duration; backward: key - 1, at key 0: D flag 0x4000 ->
 *   0x800C085C (0, E in s3) + 0x800BF1C8 (E) and stop; else S forward, D flag
 *   0x80 -> stopped (D | 0x100, time 0); sound 0x800B2D20 (s16 D+0x16) on D
 *   flag 0x20. Forward: last key: D 0x80 -> turn backward (key - 1), else key
 *   0 (+ sound on 0x20); else key + 1, key flag 0x40 -> stopped; the new key
 *   last: D 0x1 -> backward, 0x4000 -> backward + stopped, not 0x2 ->
 *   0x800C085C (0, E) + sound on 0x20.
 *   Key flag 0x2 clear: 0x800C04CC (E in a3) (position step), moved = 1. Key
 *   flag 0x10 clear or 0x4 clear: moved = 1, 0x800C00E0 (E in s1) (rotation
 *   step). moved: D 0x100 -> 0x800BF1C8 (E), else 0x800BF45C (E); not moved:
 *   0x800BF1C8 (E).
 *   Type record +0x14 s16 != -1 (frame-animated): task timer -= frame time;
 *   at <= 0: reloaded (type sound 0x169: 0.25, 0x16D: f32 0x80123E8C), the
 *   frame counter + 1 wrapped at E+0x5A, the frame E+0x58 + counter shown
 *   (colour word 0x801427C0 [frame] unless D 0x8000) when it changed.
 *   Type record +0x10 s16 == 4: the spin vector key axis * (S speed, negated
 *   when backward) -> 0x800AB750 (s8 E+0x65, vec, E+0x38, E+0x14).
 *   Key flag 0x10 clear: the scale interpolated between this key and the
 *   next (wrapping to 0) by time / duration (mirrored backward), applied to
 *   the three matrix columns. E+4 bit 2 clear: 0x80090088 (s16 E+0xE, 0, 0)
 *   unless D 0x8000; 0x800AFA84 (0x80143FC8, E); 0x8009079C (task, 1).
 *
 * 0x800C00E0 (E in s1; frame 0x60, uses s0, s2..s4 unsaved): the rotation of
 * key k: key flag 0x20 or zero duration -> 0x800BFBE8 (E+0x14, key+0x24, 1);
 * else 0x800BFD8C (t, key+0x24, next key+0x24, out sp+0x50) with t = time /
 * duration (mirrored backward), the next key wrapping when D flag 2, then
 * 0x800BFBE8 (E+0x14, out, 1). D flag 0x20: 0x800BF838 (s16 D+0x16, E+0x38,
 * S+0x24, E+0x14), in game mode 5 only within f32 0x80123E84 (squared
 * distance to the camera 0x80152818 +8).
 * 0x800C04CC (E in a3; frame 0x80): last key without D flag 2 and with 0x80:
 * nothing. Speed: key flag 0x10000008 -> key +0x34 * t (t = time / duration,
 * mirrored), else the constant-acceleration distance between the speeds +0x3C
 * of this and the next key. Step = key axis +0xC * speed, each component
 * rounded to 1/32 (trunc (x * 32) / 32); S+0x18 = old position; position =
 * step + key position; S+0x10 = |position - old| / frame time; D flag 0x20:
 * 0x800C0294 (s16 D+0x16, step) (game mode 5: within f32 0x80123E88).
 *
 * fe10-mutate targets: attract,att_rot,att_pos ; funcs: colour,turn,att_ctrl,att_sound,att_keys,att_rot,att_pos,fe_attract_anim */
#include "ported/rt/pp_rt.h"
#include <string.h>
#include <math.h>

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
    pp_st_u16(0x8012E714u + (u32)slot * 0x44u, v);
}

/* the state s turned around: from flag `from` to `to`, time mirrored on its key */
static void turn(u32 st, u32 d, u32 from, u32 to)
{
    u16 f = pp_ld_u16(st + 0xE);
    s32 k = pp_ld_s16(st + 0xC);
    pp_st_u16(st + 0xE, (u16)(f & ~from));
    pp_st_u16(st + 0xE, (u16)((f & ~from) | to));
    f32 dur = pp_ld_f32(KEY(d, k) + 0x38);
    pp_st_f32(st + 4, dur - pp_ld_f32(st + 4));
}

/* the D control flags (D flag 0x40 set); returns 1 when the function is done */
static int att_ctrl(u32 e, u32 st, u32 d)
{
    u32 f = pp_ld_u32(d + 0x10);
    if (f & 0x4000) {
        if (!(f & 0x200)) {
            if (f & 0x400) return 0;
            if (pp_ld_u16(st + 0xE) & 4) {
                turn(st, d, 4, 8);
                f = pp_ld_u32(d + 0x10);
            }
            if (f & 0x100) {
                CV(0x800BF394u, "i", "camera_aspect_ratio", 1, A(e));
                f = pp_ld_u32(d + 0x10);
            }
            pp_st_u32(d + 0x10, f & 0xFFFFFEFFu);
            return 0;
        }
        if (f & 0x400) {
            pp_st_u32(d + 0x10, f & 0xFFFFFAFFu);
            CV(0x800BF394u, "i", "camera_aspect_ratio", 1, A(e));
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
            CV(0x800BF1C8u, "i", "camera_fov_control", 1, A(e));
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
            CV(0x800BF394u, "i", "camera_aspect_ratio", 1, A(e));
        } else {
            f &= 0xFFEFFFFFu;
            pp_st_u32(d + 0x10, f);
            f |= 0x200000u;
            pp_st_u32(d + 0x10, f);
            if (!(f & 0x8000)) colour(e, 0x80142A7Au);
            CV(0x800BF1C8u, "i", "camera_fov_control", 1, A(e));
        }
    } else if (f & 0x200000) {
        f &= 0xFFDFFFFFu;
        pp_st_u32(d + 0x10, f);
        f |= 0x100000u;
        pp_st_u32(d + 0x10, f);
        if (!(f & 0x8000)) colour(e, 0x80142A78u);
        CV(0x800BF394u, "i", "camera_aspect_ratio", 1, A(e));
    }
    return 0;
}

/* the key sound on D flag 0x20 */
static void att_sound(u32 d)
{
    if (pp_ld_u32(d + 0x10) & 0x20)
        CV(0x800B2D20u, "i", "listener_position_set", 1, A((u32)(s32)pp_ld_s16(d + 0x16)));
}

/* the key steps of one frame; returns the current key's record */
static u32 att_keys(u32 e, u32 st, u32 d)
{
    pp_st_f32(st + 4, pp_ld_f32(st + 4) + pp_ld_f32(FT));
    s32 k = pp_ld_s16(st + 0xC);
    int stop = 0;
    u32 kr = KEY(d, k);
    f32 t = pp_ld_f32(st + 4);
    for (;;) {
        f32 dur = pp_ld_f32(kr + 0x38);
        if (!(dur <= t)) break;
        u16 sf = pp_ld_u16(st + 0xE);
        pp_st_f32(st + 4, t - dur);
        if (sf & 8) {
            if (k != 0) {
                pp_st_s16(st + 0xC, (s16)(k - 1));
            } else {
                u32 f = pp_ld_u32(d + 0x10);
                if (f & 0x4000) {
                    CV(0x800C085Cu, "ii", "camera_build_view_matrix", 2, A(0), A(e));
                    stop = 1;
                    CV(0x800BF1C8u, "i", "camera_fov_control", 1, A(e));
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
                    CV(0x800C085Cu, "ii", "camera_build_view_matrix", 2, A(0), A(e));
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
        CV(0x800BFBE8u, "iii", "func_800BFBE8", 3, A(m), A(kr + 0x24), A(1));
    } else {
        s32 n = k + 1;
        if (!(n < pp_ld_s16(d + 0x14)) && (pp_ld_u32(d + 0x10) & 2)) n = 0;
        u32 out = fp + 0x50;
        CV(0x800BFD8Cu, "fiii", "func_800BFD8C", 4, pp_af(t / dur), A(kr + 0x24), A(keys + (u32)n * 0x44u + 0x24), A(out));
        CV(0x800BFBE8u, "iii", "func_800BFBE8", 3, A(m), A(out), A(1));
    }
    if (!(pp_ld_u32(d + 0x10) & 0x20)) return;
    int near = 1;
    if (pp_ld_s32(0x8014A110u) == 5) {
        u32 c = 0x80152818u;
        f32 dx = pp_ld_f32(e + 0x38) - pp_ld_f32(c + 8);
        pp_st_f32(fp + 0x44, dx);
        f32 dy = pp_ld_f32(e + 0x3C) - pp_ld_f32(c + 0xC);
        pp_st_f32(fp + 0x48, dy);
        f32 dz = pp_ld_f32(e + 0x40) - pp_ld_f32(c + 0x10);
        f32 xy = dx * dx + dy * dy;
        pp_st_f32(fp + 0x4C, dz);
        f32 r2 = dz * dz + xy;
        if (pp_ld_f32(0x80123E84u) < r2) near = 0;
    }
    if (near)
        CV(0x800BF838u, "iiii", "camera_first_person", 4, A((u32)(s32)pp_ld_s16(d + 0x16)), A(e + 0x38), A(st + 0x24), A(m));
}

/* 0x800C04CC: the position step (E in a3) */
void att_pos(u32 e)
{
    PP_FRAME_ROM(fp, 0x80);
    u32 st = pp_ld_u32(e + 0x6C);
    s32 k = pp_ld_s16(st + 0xC);
    u32 d = pp_ld_u32(st);
    s32 cnt = pp_ld_s16(d + 0x14);
    u32 keys = pp_ld_u32(d + 0x1C);
    u32 kr = keys + (u32)k * 0x44u;
    if (!(k < cnt - 1)) {
        u32 f = pp_ld_u32(d + 0x10);
        if (!(f & 2) && (f & 0x80)) return;
    }
    f32 sp, t, dur;
    if (pp_ld_u32(kr + 0x40) & 0x10000008u) {
        if (pp_ld_u16(st + 0xE) & 8) { dur = pp_ld_f32(kr + 0x38); t = dur - pp_ld_f32(st + 4); }
        else { t = pp_ld_f32(st + 4); dur = pp_ld_f32(kr + 0x38); }
        sp = pp_ld_f32(kr + 0x34) * (t / dur);
    } else {
        s32 n = k + 1;
        if (!(n < cnt) && (pp_ld_u32(d + 0x10) & 2)) n = 0;
        f32 v0 = pp_ld_f32(kr + 0x3C);
        f32 v1 = pp_ld_f32(keys + (u32)n * 0x44u + 0x3C);
        f32 dv = v1 - v0;
        if (pp_ld_u16(st + 0xE) & 8) { dur = pp_ld_f32(kr + 0x38); t = dur - pp_ld_f32(st + 4); }
        else { t = pp_ld_f32(st + 4); dur = pp_ld_f32(kr + 0x38); }
        f32 acc = t * t * dv / (dur * 2.0f);
        if (v1 < v0) sp = v0 * t + acc;
        else sp = v0 * t + acc;
    }
    u32 w = fp + 0x74;
    pp_st_f32(w, pp_ld_f32(kr + 0xC));
    pp_st_f32(w + 4, pp_ld_f32(kr + 0x10));
    pp_st_f32(w + 8, pp_ld_f32(kr + 0x14));
    pp_st_f32(st + 0x18, pp_ld_f32(e + 0x38));
    pp_st_f32(st + 0x1C, pp_ld_f32(e + 0x3C));
    pp_st_f32(st + 0x20, pp_ld_f32(e + 0x40));
    f32 a = pp_ld_f32(w) * sp, b = pp_ld_f32(w + 4) * sp;
    pp_st_f32(w, a);
    pp_st_f32(w + 4, b);
    pp_st_f32(w + 8, pp_ld_f32(w + 8) * sp);
    for (u32 i = 0; i < 3; i++)
        pp_st_f32(w + 4 * i, (f32)pp_f2i_s32((f64)(pp_ld_f32(w + 4 * i) * 32.0f)) * 0.03125f);
    pp_st_f32(e + 0x38, pp_ld_f32(w) + pp_ld_f32(kr));
    pp_st_f32(e + 0x3C, pp_ld_f32(w + 4) + pp_ld_f32(kr + 4));
    pp_st_f32(e + 0x40, pp_ld_f32(w + 8) + pp_ld_f32(kr + 8));
    pp_st_f32(w, pp_ld_f32(e + 0x38) - pp_ld_f32(st + 0x18));
    pp_st_f32(w + 4, pp_ld_f32(e + 0x3C) - pp_ld_f32(st + 0x1C));
    pp_st_f32(w + 8, pp_ld_f32(e + 0x40) - pp_ld_f32(st + 0x20));
    f32 x = pp_ld_f32(w), y = pp_ld_f32(w + 4), z = pp_ld_f32(w + 8);
    f32 r = sqrtf(z * z + (x * x + y * y));
    pp_st_f32(st + 0x10, r / pp_ld_f32(FT));
    if (!(pp_ld_u32(d + 0x10) & 0x20)) return;
    int near = 1;
    if (pp_ld_s32(0x8014A110u) == 5) {
        u32 c = 0x80152818u;
        f32 dx = pp_ld_f32(e + 0x38) - pp_ld_f32(c + 8);
        pp_st_f32(fp + 0x68, dx);
        f32 dy = pp_ld_f32(e + 0x3C) - pp_ld_f32(c + 0xC);
        pp_st_f32(fp + 0x6C, dy);
        f32 dz = pp_ld_f32(e + 0x40) - pp_ld_f32(c + 0x10);
        f32 xy = dx * dx + dy * dy;
        pp_st_f32(fp + 0x70, dz);
        f32 r2 = dz * dz + xy;
        if (pp_ld_f32(0x80123E88u) < r2) near = 0;
    }
    if (near)
        CV(0x800C0294u, "ii", "func_800C0294", 2, A((u32)(s32)pp_ld_s16(d + 0x16)), A(w));
}

/* 0x800C0AC0: the animation task (task, a1) */
void fe_attract_anim(u32 task, u32 a1)
{
    PP_FRAME_ROM(fp, 0xF8);
    pp_st_u32(fp + 0xF8, task);
    pp_st_u32(fp + 0xFC, a1);
    pp_st_u8(fp + 0xCF, 0);
    if ((s16)a1 == 0) {
        CV(0x8009079Cu, "ii", "entity_transform_apply", 2, A(task), A(1));
        return;
    }
    u32 gs = pp_ld_u32(0x801174B4u);
    if (!(gs & 0x7C0000u) && !(gs & 8)) return;
    if (pp_ld_u32(0x801170FCu) != 0) return;
    u32 e = pp_ld_u32(task + 0xC);
    pp_st_u32(fp + 0xF4, e);
    u32 st = pp_ld_u32(e + 0x6C);
    u32 d = pp_ld_u32(st);
    if ((pp_ld_u32(d + 0x10) & 0x40) && att_ctrl(e, st, d)) return;
    if (pp_ld_u32(d + 0x10) & 0x100) return;
    u32 kr = att_keys(e, st, d);
    u32 kf = pp_ld_u32(kr + 0x40);
    if (!(kf & 2)) {
        CV(0x800C04CCu, "i", "att_pos", 1, A(e));
        pp_st_u8(fp + 0xCF, 1);
        kf = pp_ld_u32(KEY(d, pp_ld_s16(st + 0xC)) + 0x40);
    }
    if (!(kf & 0x10) || !(kf & 4)) {
        pp_st_u8(fp + 0xCF, 1);
        CV(0x800C00E0u, "i", "att_rot", 1, A(e));
    }
    if (pp_ld_s8(fp + 0xCF) != 0) {
        if (pp_ld_u32(d + 0x10) & 0x100) CV(0x800BF1C8u, "i", "camera_fov_control", 1, A(e));
        else CV(0x800BF45Cu, "i", "camera_look_at_point", 1, A(e));
    } else {
        CV(0x800BF1C8u, "i", "camera_fov_control", 1, A(e));
    }
    u32 ty = 0x80117530u + (u32)(s32)pp_ld_s16(e + 0x10) * 0x30u;
    if (pp_ld_s16(ty + 0x14) != -1) {
        f32 tm = pp_ld_f32(task + 0x10) - pp_ld_f32(FT);
        pp_st_f32(task + 0x10, tm);
        if (!(tm <= 0.0f)) return;
        s32 snd = pp_ld_s16(ty + 0x14);
        if (snd == 0x169) pp_st_f32(task + 0x10, 0.25f);
        else if (snd == 0x16D) pp_st_f32(task + 0x10, pp_ld_f32(0x80123E8Cu));
        s32 c = pp_ld_s16(task + 4) + 1;          /* not truncated: compared as the register */
        pp_st_s16(task + 4, (s16)c);
        if (!(c < pp_ld_s16(e + 0x5A))) { pp_st_s16(task + 4, 0); c = 0; }
        s32 fr = (s16)(pp_ld_s16(e + 0x58) + c);
        if (fr != pp_ld_s16(e + 0x50)) {
            u16 cw = pp_ld_u16(0x801427C0u + (u32)fr * 2u);
            if (!(pp_ld_u32(d + 0x10) & 0x8000))
                pp_st_u16(0x8012E714u + (u32)(s32)pp_ld_s16(e + 0xE) * 0x44u, cw);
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
        CV(0x800AB750u, "iiii", "func_800AB750", 4, A((u32)(s32)pp_ld_s8(e + 0x65)), A(v), A(e + 0x38), A(e + 0x14));
    }
    s32 k = pp_ld_s16(st + 0xC);
    kr = KEY(d, k);
    if (!(pp_ld_u32(kr + 0x40) & 0x10)) {
        s32 n = k + 1;
        if (!(n < pp_ld_s16(d + 0x14))) n = 0;
        f32 t, dur;
        if (pp_ld_u16(st + 0xE) & 8) { dur = pp_ld_f32(kr + 0x38); t = dur - pp_ld_f32(st + 4); }
        else { t = pp_ld_f32(st + 4); dur = pp_ld_f32(kr + 0x38); }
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
    if (pp_ld_u8(e + 4) & 2) return;
    if (!(pp_ld_u32(d + 0x10) & 0x8000))
        CV(0x80090088u, "iii", "entity_spawn_callback", 3, A((u32)(s32)pp_ld_s16(e + 0xE)), A(0), A(0));
    CV(0x800AFA84u, "ii", "func_800AFA84", 2, A(0x80143FC8u), A(e));
    CV(0x8009079Cu, "ii", "entity_transform_apply", 2, A(pp_ld_u32(fp + 0xF8)), A(1));
}

#define RET0 PPRet r; memset(&r, 0, sizeof r)
static PPRet t_att(const PPArg *a) { RET0; fe_attract_anim(a[0].v.i, a[1].v.i); return r; }
static PPRet t_att_rot(const PPArg *a) { RET0; att_rot(a[0].v.i); return r; }
static PPRet t_att_pos(const PPArg *a) { RET0; att_pos(a[0].v.i); return r; }
static const PPPortInfo at_800C0AC0 = { "fe_attract_anim", 0x800C0AC0u, "ii", 'v', 32, t_att, 'h' };
static const PPPortInfo at_800C00E0 = { "att_rot", 0x800C00E0u, "i", 'v', 32, t_att_rot, 'h' };
static const PPPortInfo at_800C04CC = { "att_pos", 0x800C04CCu, "i", 'v', 32, t_att_pos, 'h' };
/* Registered (batch 11). The one port of these three addresses: the raceframe lane's duplicate (race/rf_anim.c)
 * was cross-run on this file's case set and failed 6 attract cases (frame-animated objects with task frame counter and frame count 0x7FFF):
 * the ROM computes the next frame t9 + 1 as 32 bits (0x8000) and compares it with slt, so it resets the counter
 * and leaves the colour table 0x8012E714 + 0x44 * slot alone; rf_anim.c truncated it to 16 bits (-0x8000), kept
 * counting and wrote the colour table (0x80130EA8: ROM 0x30, rf_anim.c 0x00). This port passed the raceframe set too
 * (gamecore/race/rftest: 2690 / 1253 / 1525 cases), so rf_anim.c was deleted and rftest runs this file (docs/082 sec. 1.4). */
const PPPortInfo *const fe10_attract_entries[] = { &at_800C0AC0, &at_800C00E0, &at_800C04CC, NULL };
