/*
 * race_player_update — per-viewport camera and player update.
 *
 * Runs every rendered frame, from race_frame_players. In replay playback it moves
 * the viewed-car cursor (u8 0x80150C04) to the next active car. For each viewport
 * it picks the camera view: in attract mode a random view every 2.5 to 3.5 s
 * (from a linear congruential generator at 0x8011735C), and pad input cycles the
 * views. It then updates the viewport's wheel-contact average, which needs at
 * least three wheels on the ground, and places each car's model object at its
 * record position, 0.25 higher. The scan for the viewed car has no exit when no
 * car qualifies; that is the ROM's behaviour and it is kept.
 *
 * ROM: 0x800EB90C (2000 bytes)
 */
#include "runtime/pp_rt.h"
#include "race/race.h"

#define G_MODE      0x8014A110u
#define G_STATE     0x801174B4u
#define G_FLAGS_A   0x8015697Cu
#define G_FLAGS_B   0x8015699Cu
#define G_VIEWED    0x80150C04u   /* u8 viewed-car cursor (mode 2) */
#define G_NCARS2    0x801543CAu   /* s16 car count for the cursor wrap */
#define G_PREC      0x80152818u
#define G_CARS      0x8014A250u
#define G_NVIEWS    0x80151AD0u   /* s16 viewports */
#define G_VIEWS     0x80150B70u   /* stride 0x98 */
#define G_INPUT     0x8014A118u   /* stride 0x4C */
#define G_CLOCK     0x801543CCu
#define G_LAST      0x801106A4u   /* f32[] last camera change */
#define G_DELAY     0x801106B4u   /* f32[] camera hold time */
#define G_SEED      0x8011735Cu
#define G_VEC       0x801526A8u   /* f32[3] per view index, stride 12 */
#define G_PADLOCK   0x80110680u   /* s8[] per controller */
#define G_CONTACTS  0x801525F8u   /* s8[] */
#define G_AVERAGE   0x80152680u   /* f32[] */
#define G_MODELS    0x8012E700u   /* stride 0x44 */

static u32 lcg(void)
{
    u32 x = pp_ld_u32(G_SEED) * 0x41C64E6Du + 0x3039u;
    pp_st_u32(G_SEED, x);
    return x;
}

static void zero_vec(u32 v)
{
    pp_st_f32(v, 0.0f); pp_st_f32(v + 4, 0.0f); pp_st_f32(v + 8, 0.0f);
}

/* cvt.w.s under round-to-zero: the IDO unsigned conversion sequence of the
 * ROM (pp_f2i_u32: negative -> 0xFFFFFFFF; out of range traps on the R4300).
 * Here the operand is always in [0, 11). */
static u32 f2u_rz(f32 f)
{
    return pp_f2i_u32(f);
}

static void viewed_car_cycle(void)
{
    s32 v = pp_ld_u8(G_VIEWED);
    u32 rec = G_PREC + (u32)v * 0x3B8u;
    pp_st_s8(rec + 0x35C, -1);
    for (;;) {
        v++;
        rec += 0x3B8u;
        if (!(v < pp_ld_s16(G_NCARS2))) { rec = G_PREC; v = 0; }
        if (pp_ld_s16(G_CARS + (u32)v * 0x808u + 0x7C8) != 0) break;
        if (pp_ld_s8(rec + 0x35C) >= 0) break;
    }
    pp_st_s8(rec + 0x35C, 0);
    pp_st_u8(G_VIEWED, (u8)v);
}

static s32 attract_camera(u32 rec, s32 s, s32 m)
{
    u32 last = G_LAST + (u32)s * 4u, delay = G_DELAY + (u32)s * 4u;
    f32 clock = pp_ld_f32(G_CLOCK), t0 = pp_ld_f32(last);
    if (!(pp_ld_f32(delay) < clock - t0) && !(clock < t0)) return m;
    if (m == 4) return m;
    if (!(pp_call_f(0x80001578u, "", "time_since", 0) > 3.0f)) return m;
    pp_st_f32(last, pp_ld_f32(G_CLOCK));
    u32 r1 = lcg(), r2 = lcg();
    f32 a = (f32)(s32)((r1 >> 16) & 0x7FFF) * 1.0f / 32768.0f;
    pp_st_f32(delay, (f32)(a + 2.5));
    switch (f2u_rz((f32)(s32)((r2 >> 16) & 0x7FFF) * 11.0f / 32768.0f)) {
    case 0: return 0;
    case 1: zero_vec(G_VEC + (u32)s * 12u); return 1;
    case 2: return m == 3 ? m : 2;
    case 3: return m == 2 ? m : 3;
    case 4: pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(rec)); return 10;
    default:
        pp_call_v(0x800EB690u, "i", "init_camera_on_track", 1, pp_ai(rec));
        pp_st_f32(delay, 3.0f);
        return 6;
    }
}

static s32 pad_camera(u32 in, u32 rec, s32 m)
{
    if (pp_ld_s8(G_PADLOCK + pp_ld_u8(in)) != 0 && m != 4) return 5;
    if (m == 4) return m;
    if ((pp_ld_u32(in + 0x34) & pp_ld_u32(in + 4)) == 0) return m;
    m++;
    if (!(m < 4)) m = 0;
    u32 h = pp_ld_u32(in + 0x48);
    if (pp_ld_u32(pp_ld_u32(h) + 0x2C) != 0)
        pp_call_v(0x800CC8C8u, "ii", "profile_view_set", 2, pp_ai(h), pp_ai((u32)m & 0xFFu));
    if (m == 1) {
        pp_st_f32(G_VEC + (u32)(pp_ld_s8(rec + 0x35C) * 12), 0.0f);
        pp_st_f32(G_VEC + (u32)(pp_ld_s8(rec + 0x35C) * 12) + 4, 0.0f);
        pp_st_f32(G_VEC + (u32)(pp_ld_s8(rec + 0x35C) * 12) + 8, 0.0f);
    } else if (m == 2) {
        pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(rec));
        pp_st_f32(G_VIEWS + (u32)(pp_ld_s8(rec + 0x35C) * 0x98) + 0x84, pp_ld_f32(rec + 8));
        pp_st_f32(G_VIEWS + (u32)(pp_ld_s8(rec + 0x35C) * 0x98) + 0x88, pp_ld_f32(rec + 0xC) + 1.0f);
        pp_st_f32(G_VIEWS + (u32)(pp_ld_s8(rec + 0x35C) * 0x98) + 0x8C, pp_ld_f32(rec + 0x10));
    } else if (m == 3) {
        pp_call_v(0x800E9234u, "i", "init_view3", 1, pp_ai(rec));
    }
    return m;
}

static void wheel_contacts(u32 car, s32 s)
{
    u32 cnt = G_CONTACTS + (u32)s, avg = G_AVERAGE + (u32)s * 4u;
    pp_st_s8(cnt, 0);
    pp_st_f32(avg, 0.0f);
    for (u32 w = 0; w < 16u; w += 4u) {
        if (pp_ld_f32(car + 0x5EC + w) < 4.0f) {
            pp_st_s8(cnt, (s8)(pp_ld_s8(cnt) + 1));
            pp_st_f32(avg, pp_ld_f32(avg) + pp_ld_f32(car + 0x5CC + w));
        }
    }
    s32 n = pp_ld_s8(cnt);
    if (n >= 3) pp_st_f32(avg, pp_ld_f32(avg) / (f32)n);
    else pp_st_f32(avg, 0.0f);
}

/* 0x800EB90C */
void race_player_update(void)
{
    if (pp_ld_s32(G_MODE) == 2 && (pp_ld_u32(G_FLAGS_A) & 2u) && (pp_ld_u32(G_FLAGS_B) & 4u))
        viewed_car_cycle();

    u32 in = G_INPUT, view = G_VIEWS;
    for (s32 v = 0; v < pp_ld_s16(G_NVIEWS); v++, view += 0x98u, in += 0x4Cu) {
        u32 c = pp_ld_u8(view + 0x94);
        u32 rec = G_PREC + c * 0x3B8u, car = G_CARS + c * 0x808u;
        s32 m = pp_ld_s8(rec + 0x35D);
        s32 s = pp_ld_s8(rec + 0x35C);
        if (pp_ld_u32(G_STATE) & 8u) m = attract_camera(rec, s, m);
        else m = pad_camera(in, rec, m);
        if (m != pp_ld_s8(rec + 0x35D)) {
            pp_st_s8(rec + 0x35E, (s8)m);
            pp_st_s8(rec + 0x35D, (s8)m);
        }
        pp_call_v(0x800EB028u, "i", "setcamview", 1, pp_ai(rec));
        wheel_contacts(car, s);
    }

    pp_call_v(0x800CFCA8u, "", "blink_resurrecting_cars", 0);
    for (s32 i = 0; i < 6; i++) {
        u32 car = G_CARS + (u32)i * 0x808u;
        if (pp_ld_s16(car + 0x7C8) == 0) continue;
        u32 rec = G_PREC + (u32)i * 0x3B8u;
        s32 model = pp_ld_s32(rec + 0xF4);
        if (model < 0 || pp_ld_s8(car + 0x7CC) == 2 || pp_ld_s8(car + 0x7DF) != 0) continue;
        u32 obj = pp_ld_u32(G_MODELS + (u32)((s16)model * 0x44) + 8);
        pp_st_f32(obj + 0x24, pp_ld_f32(rec + 8));
        pp_st_f32(obj + 0x28, pp_ld_f32(rec + 0xC));
        f32 y = pp_ld_f32(obj + 0x28);          /* ROM order: y re-read before z is stored */
        pp_st_f32(obj + 0x2C, pp_ld_f32(rec + 0x10));
        pp_st_f32(obj + 0x28, y + 0.25f);
        pp_call_v(0x8008D6B0u, "ii", "func_8008D6B0", 2, pp_ai(rec + 0x50), pp_ai(obj));
    }
}
