/* game/race/respawn.c — hand decompilation of the car reset / respawn
 * caller race_car_reset (ROM 0x800E543C..0x800E56F7, 700 bytes), docs/066.
 *
 *   void race_car_reset(s32 action, s32 index)
 *
 * action and index arrive as o32 words; the ROM uses the low 16 bits of each
 * sign-extended (index: sll/sra 16; action: lh of its home slot sp+0x4A).
 * action 0 = reset in place (camera back to the slot's setting), != 0 =
 * respawn with the replay/attract camera (6, or index + 6), 2 = "out of the
 * race" when the elimination rule 0x80142760 is on.
 *
 * Flow (from the ROM disassembly):
 *  1. elimination (s8 0x80142760 != 0), rec+0x359 == 0, action == 2:
 *     rec+0x359 = 1 (out), car+0x640 = 0, race_finish_place 0x800D1CE0(index,
 *     rec+0x4 [f32 passed in a1]), car+0x71C = 1, return.
 *  2. otherwise: rec+0x359 < 0 -> 0; car+0x71C = 0; slot = 0x80153E88 +
 *     index*8 (8-byte slot records: +5 camera, +7 kind);
 *     action == 0: car+0x6D0 = mode 2 ? 0 : slot+5; 0x800C4F68(0, car, 0)
 *     action != 0: car+0x6D0 = mode 2 ? 6 : index + 6
 *  3. 0x800D3B28(car) — the respawn re-placement (car back on the road);
 *     rec+0x358 = 0; twelve car fields cleared (forces / spin, see list);
 *     mode != 2 || car+0x7C6 == 0 -> 0x800D5E64(car);
 *     slot kind 6 (battle): action != 0 -> car+0x730 (gear) =
 *     (f32)(s32)car+0x6BC >= 44.0 ? 2 : 1; rec+0x364 = 0.0;
 *  4. sim run flag s16 0x801525F0 = 1.
 * 44.0 is a ROM immediate (lui 0x4230). Records 0x80152818 + i*0x3B8, cars
 * 0x8014A250 + i*0x808, mode s32 0x8014A110. */
#include "runtime/pp_rt.h"
#include "race/race.h"
#include <math.h>

#define G_ELIM     0x80142760u
#define G_MODE     0x8014A110u
#define G_SLOTS    0x80153E88u
#define G_RUN      0x801525F0u
#define G_CARS     0x8014A250u
#define G_PREC     0x80152818u

void race_car_reset(s32 action_w, s32 index_w)
{
    s32 action = (s16)action_w, index = (s16)index_w;
    u32 rec = G_PREC + (u32)index * 0x3B8u;
    u32 car = G_CARS + (u32)index * 0x808u;

    if (pp_ld_s8(G_ELIM) != 0 && pp_ld_s8(rec + 0x359) == 0 && action == 2) {
        pp_st_s8(rec + 0x359, 1);
        pp_st_s8(car + 0x640, 0);
        /* o32 (int, float): a1 carries the f32 bits of rec+4 */
        pp_call_v(0x800D1CE0u, "if", "race_finish_place", 2, pp_ai((u32)index), pp_af(pp_ld_f32(rec + 4)));
        pp_st_s16(car + 0x71C, 1);
        return;
    }
    if (pp_ld_s8(rec + 0x359) < 0) pp_st_s8(rec + 0x359, 0);
    pp_st_s16(car + 0x71C, 0);
    u32 slot = G_SLOTS + (u32)index * 8u;
    if (action == 0) {
        pp_st_s16(car + 0x6D0, pp_ld_s32(G_MODE) == 2 ? 0 : (s16)pp_ld_u8(slot + 5));
        pp_call_v(0x800C4F68u, "iii", "car_place_on_path", 3, pp_ai(0), pp_ai(car), pp_ai(0));
    } else {
        pp_st_s16(car + 0x6D0, (s16)(pp_ld_s32(G_MODE) == 2 ? 6 : index + 6));
    }
    pp_call_v(0x800D3B28u, "i", "race_respawn_place", 1, pp_ai(car));
    pp_st_s8(rec + 0x358, 0);
    /* store order of the ROM (swc1 $f0 = 0.0) */
    pp_st_f32(car + 0x598, 0.0f); pp_st_f32(car + 0x594, 0.0f); pp_st_f32(car + 0x804, 0.0f);
    pp_st_f32(car + 0x53C, 0.0f); pp_st_f32(car + 0x538, 0.0f); pp_st_f32(car + 0x800, 0.0f);
    pp_st_f32(car + 0x4E0, 0.0f); pp_st_f32(car + 0x4DC, 0.0f); pp_st_f32(car + 0x7FC, 0.0f);
    pp_st_f32(car + 0x7F8, 0.0f); pp_st_f32(car + 0x480, 0.0f); pp_st_f32(car + 0x484, 0.0f);
    if (pp_ld_s32(G_MODE) != 2 || pp_ld_s16(car + 0x7C6) == 0)
        pp_call_v(0x800D5E64u, "i", "car_sounds_start", 1, pp_ai(car));
    if (pp_ld_u8(slot + 7) == 6) {
        if (action != 0)
            pp_st_s8(car + 0x730, (f32)pp_ld_s32(car + 0x6BC) >= 44.0f ? 2 : 1);
        pp_st_f32(rec + 0x364, 0.0f);
    }
    pp_st_s16(G_RUN, 1);
}

/* ==========================================================================
 * 0x800D3B28 race_respawn_place (ROM 0x800D3B28..0x800D4D83, 4700 bytes):
 * puts a car back on the road. Called by race_car_reset (above) with the car
 * struct. Hand decompilation from the ROM disassembly (docs/066 sec. 2);
 * the misnamed wave-2 override `stunt_combo_display` was only a structural
 * reference.
 *
 * Car fields (car = 0x8014A250 + i*0x808): +0x7C6 s16 slot; +0x6C0 f32 time
 * of the last placement (0 = first placement of the race); +0x6CC s8 "reset
 * requested"; +0x6CD s8; +0x714 f32 car clock; +0x660 f32[3] placement
 * position; +0x678 orientation block; +0x704 f32[3] grid offset; +0x6BC s32
 * speed after placement; +0x7E2/+0x7E4 s16 current/next checkpoint.
 * Record rec = 0x80152818 + slot*0x3B8. Slot records 0x80153E88 + slot*8
 * (+7 kind: 6 = battle arena: places on the arena node graph).
 *
 * Constants: the ROM's rodata floats are read from the mirror (K_*), the lui
 * immediates (2.0, 3.0, 10.0, 20.0, 1.5) are literals of the code. The
 * unsigned-byte -> float conversions keep the ROM's (never-taken) +2^32 fix.
 *
 * Callees (pp_call; IPA maps as in the wave-2 gate, wave2/vehicle/test/ipa_maps.txt):
 *   0x8008D6B0 copy orientation   0x800D11BC car refresh   0x800D14F4 quaternion
 *   0x800C4180 heading            0x800C4200 ground probe  0x800C40E8 set heading
 *   0x80008730 sinf  0x800088F0 cosf   0x800D348C arena node (IPA s0,s2,s3)
 *   0x800C46D0 orient on path (IPA a0,a1,a2,s0)   0x800C4C9C route marker
 *   0x800D2C10 route section   0x800D2A74 distance to finish
 *   0x800D2928 walk the road   0x800015BC vi deadline   0x800D24C8 checkpoint
 *   0x8009E820 rotate offset
 * ========================================================================== */
#define G_LAST_HIT   0x80117360u   /* f32[slot] battle: time of last placement */
#define G_ARENA_ON   0x801407B0u   /* s8 */
#define G_GRID_OFS   0x801210E8u   /* f32[3] per slot / camera index, stride 12 */
#define G_ROAD       0x801407F0u
#define G_ROUTES     0x8012E5E8u   /* AI routes: u16 count, u32 points (8-byte) */
#define G_CPH        0x80151CE8u
#define G_SETTLE     0x80154390u   /* f32 */
#define G_LAPS       0x80152734u
#define G_STATE      0x801174B4u
#define K_184        0x80124184u
#define K_188        0x80124188u
#define K_18C        0x8012418Cu
#define K_FAR        0x80124190u
#define K_194        0x80124194u
#define K_198        0x80124198u
#define K_19C        0x8012419Cu
#define K_MAXSPD     0x801241A0u
#define G_UP         0x8011418Cu   /* default orientation block */

static f32 u8f(u32 a)                       /* lbu; cvt.s.w; bgez / +2^32 */
{
    s32 v = pp_ld_u8(a);
    f32 f = (f32)v;
    if (v < 0) f += 4294967296.0f;
    return f;
}
static void st3(u32 dst, f32 x, f32 y, f32 z) { pp_st_f32(dst, x); pp_st_f32(dst + 4, y); pp_st_f32(dst + 8, z); }
static void cp3(u32 dst, u32 src) { st3(dst, pp_ld_f32(src), pp_ld_f32(src + 4), pp_ld_f32(src + 8)); }
static void zero_grid(u32 car) { pp_st_f32(car + 0x704, 0.0f); pp_st_f32(car + 0x708, 0.0f); pp_st_f32(car + 0x70C, 0.0f); }
static int mode_is(s32 m, s32 a, s32 b, s32 c, s32 d) { return m == a || m == b || m == c || m == d; }
static int mode_is3(s32 m, s32 a, s32 b, s32 c) { return m == a || m == b || m == c; }
/* arena node record: road graph nodes (+0xC: s16[3] points, stride 6) */
static u32 node_pt(s32 node, s32 idx) { return pp_ld_u32(pp_ld_u32(G_ROAD + 0xC) + (u32)node * 16u + 0xC) + (u32)idx * 6u; }
static void place_at(u32 car, u32 pt)       /* x, y + 3.0, z from s16 points */
{
    pp_st_f32(car + 0x660, (f32)pp_ld_s16(pt));
    pp_st_f32(car + 0x664, (f32)pp_ld_s16(pt + 2) + 3.0f);
    pp_st_f32(car + 0x668, (f32)pp_ld_s16(pt + 4));
}
static void checkpoint(u32 car)
{
    if ((s32)pp_call_i(0x800015BCu, "", "viDeadlinePassed", 0) == 0)
        pp_call_v(0x800D24C8u, "if", "race_passed_checkpoint", 2, pp_ai(car), pp_af(pp_ld_f32(car + 0x714)));
}
static void orient_on_path(s32 arena, s32 idx, s32 node, u32 car)
{
    pp_call_v(0x800C46D0u, "iiii", "camera_follow_path", 4, pp_ai((u32)arena), pp_ai((u32)idx), pp_ai((u32)node), pp_ai(car + 0x678));
}

void race_respawn_place(u32 car)
{
    PP_FRAME(fp, 0x60);                                                   /* frame */
    const u32 o_head = fp + 0x00, o_head2 = fp + 0x04, o_probe = fp + 0x08, o_node = fp + 0x18, o_idx = fp + 0x1C, /* frame */
              o_node2 = fp + 0x20, o_idx2 = fp + 0x24, o_vec = fp + 0x30, o_save = fp + 0x40;                /* frame */
    s32 slot = pp_ld_s16(car + 0x7C6);

    if (pp_ld_s8(G_ELIM) != 0 && pp_ld_f32(car + 0x6C0) != 0.0f && pp_ld_s8(car + 0x6CC) == 0) return;
    pp_st_s8(car + 0x6CC, 0);
    s32 arena = pp_ld_u8(G_SLOTS + 7 + (u32)slot * 8u) == 6;
    if (arena) {
        u32 h = G_LAST_HIT + (u32)pp_ld_s16(car + 0x7C6) * 4u;
        if (pp_ld_f32(car + 0x714) < pp_ld_f32(h)) pp_st_f32(h, 0.0f);
    }
    s32 relocate = 0;
    if (arena && pp_ld_s8(car + 0x6CD) == 0 && pp_ld_s8(G_ARENA_ON) != 0) {
        u32 h = G_LAST_HIT + (u32)pp_ld_s16(car + 0x7C6) * 4u;
        f32 now = pp_ld_f32(car + 0x714);
        if (pp_ld_f32(h) + 2.0f < now && pp_ld_s8(G_ELIM) == 0) { relocate = 1; pp_st_f32(h, now); }
    }
    f32 placed = pp_ld_f32(car + 0x6C0);
    pp_st_s8(car + 0x6CD, 0);

    if (placed == 0.0f) {
        /* first placement of the race: keep the grid position */
        cp3(car + 0x6D4, car + 0x66C);
        pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(car + 0x678), pp_ai(car + 0x6E0));
        s32 mode = pp_ld_s32(G_MODE);
        if (mode == 6 || mode == 4 || mode == 5 || (!arena && pp_ld_s16(car + 0x6D0) >= 6)) zero_grid(car);
        else cp3(car + 0x704, G_GRID_OFS + (u32)(pp_ld_s16(car + 0x6D0) * 12));
        pp_st_s16(car + 0x6C4, -1);
        pp_call_v(0x800D11BCu, "i", "syminit", 1, pp_ai(car));
        if (pp_ld_u32(G_STATE) & 8) {
            /* attract: start at the route's speed for the current section */
            s32 route = pp_ld_s16(G_PREC + (u32)slot * 0x3B8u + 0x33C);
            s32 sec = pp_ld_s16(G_CPH + (u32)(pp_ld_s16(car + 0x7E2) * 0x50) + (u32)(route * 2) + 0x30);
            u32 pts = pp_ld_u32(G_ROUTES + 4 + (u32)route * 8u);
            s32 v = pp_f2i_s32(u8f(pts + (u32)sec * 8u + 6) * pp_ld_f32(K_184) / 2.0f);
            pp_st_s32(car + 0x6BC, v);
            f32 fv = (f32)v;
            pp_st_f32(car + 0x9C, fv);
            pp_st_f32(car + 0x48, fv);
            pp_st_f32(car + 0xA8, (f32)v);
            pp_st_f32(car + 0x478, pp_ld_f32(car + 0x9C) / pp_ld_f32(car + 0x430));
            pp_st_f32(car + 0xB4, (f32)v);
            pp_st_f32(car + 0x4D4, pp_ld_f32(car + 0xA8) / pp_ld_f32(car + 0x48C));
            pp_st_f32(car + 0xC0, (f32)v);
            pp_st_f32(car + 0x530, pp_ld_f32(car + 0xB4) / pp_ld_f32(car + 0x4E8));
            pp_st_f32(car + 0x58C, pp_ld_f32(car + 0xC0) / pp_ld_f32(car + 0x544));
        }
        pp_st_s16(G_CARS + (u32)slot * 0x808u + 0x71C, 1);
        return;
    }

    u32 rec = G_PREC + (u32)slot * 0x3B8u;
    if (relocate) {
        /* arena: drop the car where it is, facing along the ground */
        pp_st_s32(car + 0x6BC, 0);
        cp3(car + 0x660, car + 0x22C);
        pp_call_v(0x800C4180u, "ii", "matrix_heading", 2, pp_ai(car + 0x7A0), pp_ai(o_head));
        pp_st_f32(o_head, -pp_ld_f32(o_head));
        u32 hit = pp_call_i(0x800C4200u, "iii", "camera_trigger_check", 3, pp_ai(car + 0x660), pp_ai(o_probe), pp_ai(car + 0x678));
        s32 blocked;
        f32 s, c;
        if (hit) {
            if (pp_ld_u16(hit) & 0x2000) blocked = 1;
            else {
                pp_call_v(0x800C4180u, "ii", "matrix_heading", 2, pp_ai(car + 0x678), pp_ai(o_head2));
                s = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(o_head) + pp_ld_f32(o_head2)));
                c = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(o_head) + pp_ld_f32(o_head2)));
                pp_call_v(0x800C40E8u, "ffi", "mat3_rot02", 3, pp_af(-s), pp_af(c), pp_ai(car + 0x678));
                blocked = 0;
            }
        } else {
            s = pp_call_f(0x80008730u, "f", "sinf", 1, pp_af(pp_ld_f32(o_head)));
            c = pp_call_f(0x800088F0u, "f", "cosf", 1, pp_af(pp_ld_f32(o_head)));
            pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(G_UP), pp_ai(car + 0x678));
            pp_call_v(0x800C40E8u, "ffi", "mat3_rot02", 3, pp_af(-s), pp_af(c), pp_ai(car + 0x678));
            blocked = 0;
        }
        if (!blocked) {
            pp_st_u32(car + 0x7D4, pp_ld_u32(car + 0x7D4) & ~0x10u);
            pp_st_s8(car + 0x640, 0);
            pp_st_f32(car + 0x664, pp_ld_f32(car + 0x664) + 10.0f);
            pp_st_f32(car + 0x70C, 0.0f); pp_st_f32(car + 0x708, 0.0f); pp_st_f32(car + 0x704, 0.0f);
            goto tail;
        }
    }

    {
        f32 scale = pp_ld_s8(rec + 0x309) ? pp_ld_f32(K_188) : pp_ld_f32(K_18C);
        pp_st_s8(car + 0x7EA, 0);
        pp_st_s8(rec + 0x308, pp_ld_s8(car + 0x7EA));
        pp_st_s8(car + 0x7EB, 0);
        pp_st_s8(rec + 0x309, pp_ld_s8(car + 0x7EB));
        pp_st_s8(rec + 0x311, -1);
        pp_st_s8(rec + 0x310, -1);
        pp_st_f32(rec + 0x30C, pp_ld_f32(car + 0x714));
        pp_st_s8(car + 0x7DF, 1);

        if (arena) {
            pp_call_v(0x800D348Cu, "iii", "respawn_node_select", 3, pp_ai(car), pp_ai(o_node), pp_ai(o_idx));
            s32 node = pp_ld_s32(o_node);
            if (node >= 0 && pp_ld_u8(pp_ld_u32(G_ROAD + 0xC) + (u32)node * 16u) == 2) {
                place_at(car, node_pt(node, pp_ld_s32(o_idx)));     /* (the ROM stores +0x6BC = 0 between y and z) */
                pp_st_s32(car + 0x6BC, 0);
                orient_on_path(1, pp_ld_s32(o_idx), pp_ld_s32(o_node), car);
                pp_st_s8(car + 0x640, 0);
                pp_st_f32(car + 0x70C, 0.0f);
                pp_st_u32(car + 0x7D4, pp_ld_u32(car + 0x7D4) & ~0x10u);
                pp_st_f32(car + 0x708, 0.0f); pp_st_f32(car + 0x704, 0.0f);
                goto tail;
            }
        } else {
            /* nearest point of the car's AI route inside the current section */
            s32 route = pp_ld_s16(G_PREC + (u32)pp_ld_s16(car + 0x7C6) * 0x3B8u + 0x33C);
            f32 x = pp_ld_f32(car + 0x66C), y = pp_ld_f32(car + 0x670), z = pp_ld_f32(car + 0x674);
            f32 best = pp_ld_f32(K_FAR);
            s32 bi = 0;
            u32 r = G_ROUTES + (u32)route * 8u;
            s32 cp = pp_ld_s16(car + 0x7E2), nx = pp_ld_s16(car + 0x7E4);
            s32 end = nx < cp ? (s32)pp_ld_u16(r) : pp_ld_s16(G_CPH + (u32)(nx * 0x50) + (u32)(route * 2) + 0x30);
            s32 i = pp_ld_s16(G_CPH + (u32)(cp * 0x50) + (u32)(route * 2) + 0x30);
            if (i < end) {
                u32 p = pp_ld_u32(r + 4) + (u32)i * 8u;
                for (; i < end; i++, p += 8) {
                    f32 dx = (f32)pp_ld_s16(p) - x, dy = (f32)pp_ld_s16(p + 2) - y, dz = (f32)pp_ld_s16(p + 4) - z;
                    f32 d = dx * dx + dy * dy + dz * dz;
                    if (d < best) { best = d; bi = i; }
                }
            }
            pp_st_s32(o_node, route);
            pp_st_s32(o_idx, bi);
            pp_call_v(0x800C4C9Cu, "ii", "car_route_marker_init", 2, pp_ai(car), pp_ai((u32)(s32)(s16)bi));
        }

        /* walk forward along the road from (node, idx) by the settle distance */
        pp_st_f32(car + 0x6C8, pp_ld_f32(car + 0x714));
        s32 mode = pp_ld_s32(G_MODE);
        pp_st_f32(G_SETTLE, mode == 5 || mode == 0 || mode == 1 || mode == 3 || mode == 2 ? pp_ld_f32(K_194) : 1.5f);
        f32 gap = pp_ld_f32(car + 0x6C8) - pp_ld_f32(car + 0x6C0) + pp_ld_f32(G_SETTLE);
        s32 node = pp_ld_s32(o_node), idx = pp_ld_s32(o_idx);
        if (mode_is(mode, 1, 6, 4, 5) || pp_ld_s8(G_ARENA_ON) != 0) pp_st_s32(car + 0x6BC, 0);
        else if (pp_ld_s32(car + 0x6BC) < 0) pp_st_s32(car + 0x6BC, 1);
        else if (arena) {
            u32 pt = node >= 0 ? node_pt(node, idx) : pp_ld_u32(G_ROAD + 4) + (u32)idx * 6u;
            u32 sec = pp_call_i(0x800D2C10u, "ii", "path_nearest_point", 2, pp_ai(pt), pp_ai(0));
            pp_st_s32(car + 0x6BC, pp_f2i_s32(u8f(pp_ld_u32(G_ROUTES + 4) + sec * 8u + 6) * pp_ld_f32(K_198)));
        } else {
            pp_st_s32(car + 0x6BC, pp_f2i_s32(u8f(pp_ld_u32(G_ROUTES + 4 + (u32)node * 8u) + (u32)idx * 8u + 6) * pp_ld_f32(K_19C)));
        }
        f32 spd = (f32)pp_ld_s32(car + 0x6BC);
        if (pp_ld_f32(K_MAXSPD) < spd) { pp_st_s32(car + 0x6BC, 146); spd = (f32)146; }
        s32 dist = pp_f2i_s32(spd * scale * gap / 20.0f);
        s32 nxc = pp_ld_s16(car + 0x7E4);
        if (pp_ld_s16(G_CPH + 4) == nxc && pp_ld_s16(G_LAPS) == pp_ld_s8(car + 0x7E8) + 1 && !mode_is(pp_ld_s32(G_MODE), 1, 4, 6, 5)) {
            s32 left = (s32)pp_call_i(0x800D2A74u, "iiii", "path_dist_to_section", 4, pp_ai((u32)arena), pp_ai((u32)node),
                                      pp_ai((u32)idx), pp_ai((u32)nxc)) / 2;
            if (left < dist) dist = left;        /* never past the finish line */
        }
        pp_call_v(0x800D2928u, "iiiiii", "path_pos_advance", 6, pp_ai((u32)arena), pp_ai((u32)node), pp_ai((u32)idx),
                  pp_ai((u32)dist), pp_ai(o_node2), pp_ai(o_idx2));
        s32 n2 = pp_ld_s32(o_node2);
        if (n2 >= 0) {
            if (arena) {
                place_at(car, node_pt(n2, pp_ld_s32(o_idx2)));
                if (!mode_is3(pp_ld_s32(G_MODE), 1, 6, 4)) {
                    s32 lim = pp_ld_s16(G_CPH + (u32)(pp_ld_s16(car + 0x7E4) * 0x50) + (u32)(pp_ld_s32(o_node2) * 2) + 0x38);
                    if (lim >= 0 && !(pp_ld_s32(o_idx2) < lim)) checkpoint(car);
                }
            } else {
                s32 cp = pp_ld_s16(car + 0x7E2), nx = pp_ld_s16(car + 0x7E4);
                place_at(car, pp_ld_u32(G_ROUTES + 4 + (u32)n2 * 8u) + (u32)pp_ld_s32(o_idx2) * 8u);
                s32 i2 = pp_ld_s32(o_idx2), nn = pp_ld_s32(o_node2);
                if ((nx < cp && i2 < pp_ld_s16(G_CPH + (u32)(cp * 0x50) + (u32)(nn * 2) + 0x30))
                    || (cp < nx && !(i2 < pp_ld_s16(G_CPH + (u32)(nx * 0x50) + (u32)(nn * 2) + 0x30))))
                    checkpoint(car);
            }
        } else {
            place_at(car, pp_ld_u32(G_ROAD + 4) + (u32)pp_ld_s32(o_idx2) * 6u);
            if (!mode_is3(pp_ld_s32(G_MODE), 1, 6, 4)) {
                s32 cp = pp_ld_s16(car + 0x7E2), nx = pp_ld_s16(car + 0x7E4), i2 = pp_ld_s32(o_idx2);
                if ((nx < cp && i2 < pp_ld_s16(G_CPH + (u32)(cp * 0x50) + 0x2E))
                    || (cp < nx && !(i2 < pp_ld_s16(G_CPH + (u32)(nx * 0x50) + 0x2E))))
                    checkpoint(car);
            }
        }
        if (!mode_is(pp_ld_s32(G_MODE), 1, 6, 4, 5)) pp_st_s32(car + 0x6BC, 58);
        orient_on_path(arena, pp_ld_s32(o_idx2), pp_ld_s32(o_node2), car);
        if (arena) {
            if (pp_ld_s32(G_MODE) == 2) cp3(car + 0x704, G_GRID_OFS + 0x48);
            else cp3(car + 0x704, G_GRID_OFS + (u32)(pp_ld_s16(car + 0x7C6) * 12) + 0x48);
            s32 m = pp_ld_s32(G_MODE);
            if (m != 6 && m != 4 && m != 5 && pp_ld_s8(G_ARENA_ON) == 0) {
                pp_call_v(0x8009E820u, "iii", "vec3_mul_mat3", 3, pp_ai(car + 0x704), pp_ai(o_vec), pp_ai(car + 0x678));
                pp_st_f32(car + 0x660, pp_ld_f32(o_vec) + pp_ld_f32(car + 0x660));
                pp_st_f32(car + 0x664, pp_ld_f32(o_vec + 4) + pp_ld_f32(car + 0x664));
                pp_st_f32(car + 0x668, pp_ld_f32(o_vec + 8) + pp_ld_f32(car + 0x668));
            } else {
                zero_grid(car);
            }
        }
        zero_grid(car);
    }

tail:
    pp_call_v(0x800D14F4u, "ii", "make_quat_from_uvs", 2, pp_ai(car + 0x2EC), pp_ai(car + 0x69C));
    pp_call_v(0x800D14F4u, "ii", "make_quat_from_uvs", 2, pp_ai(car + 0x678), pp_ai(car + 0x6AC));
    {
        /* keep the new quaternion in the same hemisphere as the old one */
        f32 diff = 0.0f, sum = 0.0f;
        for (s16 k = 0; k < 4; k = (s16)(k + 1)) {
            f32 a = pp_ld_f32(car + 0x6AC + (u32)k * 4u), b = pp_ld_f32(car + 0x69C + (u32)k * 4u);
            diff += fabsf(b - a);
            sum += fabsf(a + b);
        }
        if (sum < diff)
            for (s16 k = 0; k < 4; k = (s16)(k + 1)) pp_st_f32(car + 0x6AC + (u32)k * 4u, -pp_ld_f32(car + 0x6AC + (u32)k * 4u));
    }
    pp_st_s16(car + 0x6C4, 0);
    pp_call_v(0x8008D6B0u, "ii", "math_utility", 2, pp_ai(car + 0x7A0), pp_ai(car + 0x6E0));
    cp3(car + 0x6D4, car + 0x794);
    cp3(o_save, car + 0x220);
    pp_call_v(0x800D11BCu, "i", "syminit", 1, pp_ai(car));
    pp_st_f32(car + 0x5CC, 0.0f); pp_st_f32(car + 0xC4, 0.0f); pp_st_s16(car + 0x62C, 0); pp_st_s16(rec + 0x344, 0);
    pp_st_s16(car + 0x62E, 0); pp_st_f32(car + 0xD0, 0.0f); pp_st_f32(car + 0x5D0, 0.0f); pp_st_s16(rec + 0x346, 0);
    pp_st_s16(car + 0x630, 0); pp_st_f32(car + 0xDC, 0.0f); pp_st_f32(car + 0x5D4, 0.0f); pp_st_s16(rec + 0x348, 0);
    pp_st_s16(car + 0x632, 0); pp_st_f32(car + 0xE8, 0.0f); pp_st_f32(car + 0x5D8, 0.0f); pp_st_s16(rec + 0x34A, 0);
    pp_st_s8(car + 0x642, 0);
    pp_st_s8(car + 0x641, 0);
    pp_st_s8(car + 0x643, pp_ld_s8(car + 0x642));
    cp3(car + 0x220, o_save);
    pp_st_s8(rec + 0xED, 1);
}
