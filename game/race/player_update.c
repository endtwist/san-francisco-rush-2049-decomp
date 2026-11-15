/* gamecore/race/player_update.c — hand decompilation of the per-viewport
 * player update 0x800EB90C (2,000 bytes, ROM 0x800EB90C..0x800EC0DB; docs/066
 * sec. 8). Caller: race_frame_players 0x800EC0DC (race_frame.c), every
 * rendered frame, after 0x800E847C.
 *
 * What it does:
 *  1. mode 2 (replay playback) with 0x8015697C & 2 and 0x8015699C & 4: moves
 *     the "viewed car" cursor u8 0x80150C04 to the next car that is active
 *     (car+0x7C8) or whose rec+0x35C is >= 0, clearing the old record's
 *     +0x35C to -1 and the new one's to 0. The scan has no exit when no car
 *     qualifies — ROM behaviour, kept.
 *  2. per viewport v (count s16 0x80151AD0, viewport 0x80150B70 + v*0x98,
 *     its car index u8 +0x94; input struct 0x8014A118 + v*0x4C):
 *     view mode m = rec+0x35D, view index s = rec+0x35C;
 *     - attract (state 0x801174B4 & 8): every rand-chosen delay (f32
 *       0x801106B4[s], since f32 0x801106A4[s]) — or when the race clock went
 *       backwards — and m != 4 and 0x80001578() > 3.0: two LCG draws from
 *       0x8011735C (x*0x41C64E6D + 0x3039, value (x>>16)&0x7FFF); the next
 *       delay = r1/32768 + 2.5 (computed in double, as the ROM does), choice =
 *       (u32)(r2*11/32768): 0 -> m=0; 1 -> m=1 and the 12-byte vector
 *       0x801526A8[s] zeroed; 2 -> m=2 unless m==3; 3 -> m=3 unless m==2;
 *       4 -> 0x800E9234(rec), m=10; else -> m=6, 0x800EB690(rec), delay 3.0.
 *     - otherwise: s8 0x80110680[input+0 (u8)] set and m != 4 -> m=5; else
 *       m != 4 and (input+0x34 & input+4): m = (m+1) % 4, then
 *       0x800CC8C8(input+0x48, m & 0xFF) when **(input+0x48)+0x2C != 0;
 *       m==1 zeroes 0x801526A8[rec+0x35C]; m==2: 0x800E9234(rec) and the
 *       viewport (index rec+0x35C, re-read after the call) +0x84 = rec
 *       position + (0, 1, 0); m==3: 0x800E9234(rec).
 *     - m != rec+0x35D -> rec+0x35E = rec+0x35D = m; 0x800EB028(rec);
 *     - wheel contact average: count s8 0x801525F8[s], f32 0x80152680[s] =
 *       mean of car+0x5CC[i] over the wheels with car+0x5EC[i] < 4.0, only if
 *       at least 3 wheels touch (else 0).
 *  3. 0x800CFCA8; then for each of 6 cars with car+0x7C8 != 0, rec+0xF4 >= 0,
 *     car+0x7CC != 2 and car+0x7DF == 0: the model's object
 *     (*(0x8012E700 + (s16)rec+0xF4 * 0x44 + 8)) +0x24 = rec position with
 *     y + 0.25, then 0x8008D6B0(rec+0x50, object).
 *
 * The constants (2.5, 3.0, 11.0, 32768, 4.0, 0.25, 1.0, LCG terms) are
 * immediates of the ROM code; the switch's jump table (0x8012455C) is ROM
 * control flow, written as a C switch. Every float op is single precision
 * except the delay sum (cvt.d.s / add.d / cvt.s.d in the ROM). */
#include "ported/rt/pp_rt.h"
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
    s32 v = (s32)pp_ld_u8(G_VIEWED);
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
    pp_st_f32(delay, (f32)((f64)a + 2.5));
    switch (f2u_rz((f32)(s32)((r2 >> 16) & 0x7FFF) * 11.0f / 32768.0f)) {
    case 0: return 0;
    case 1: zero_vec(G_VEC + (u32)s * 12u); return 1;
    case 2: return m == 3 ? m : 2;
    case 3: return m == 2 ? m : 3;
    case 4: pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai(rec)); return 10;
    default:
        pp_call_v(0x800EB690u, "i", "func_800EB690", 1, pp_ai(rec));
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
        pp_call_v(0x800CC8C8u, "ii", "func_800CC8C8", 2, pp_ai(h), pp_ai((u32)m & 0xFFu));
    if (m == 1) {
        pp_st_f32(G_VEC + (u32)(pp_ld_s8(rec + 0x35C) * 12), 0.0f);
        pp_st_f32(G_VEC + (u32)(pp_ld_s8(rec + 0x35C) * 12) + 4, 0.0f);
        pp_st_f32(G_VEC + (u32)(pp_ld_s8(rec + 0x35C) * 12) + 8, 0.0f);
    } else if (m == 2) {
        pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai(rec));
        pp_st_f32(G_VIEWS + (u32)(pp_ld_s8(rec + 0x35C) * 0x98) + 0x84, pp_ld_f32(rec + 8));
        pp_st_f32(G_VIEWS + (u32)(pp_ld_s8(rec + 0x35C) * 0x98) + 0x88, pp_ld_f32(rec + 0xC) + 1.0f);
        pp_st_f32(G_VIEWS + (u32)(pp_ld_s8(rec + 0x35C) * 0x98) + 0x8C, pp_ld_f32(rec + 0x10));
    } else if (m == 3) {
        pp_call_v(0x800E9234u, "i", "func_800E9234", 1, pp_ai(rec));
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
        pp_call_v(0x800EB028u, "i", "func_800EB028", 1, pp_ai(rec));
        wheel_contacts(car, s);
    }

    pp_call_v(0x800CFCA8u, "", "func_800CFCA8", 0);
    for (s32 i = 0; i < 6; i++) {
        u32 car = G_CARS + (u32)i * 0x808u;
        if (pp_ld_s16(car + 0x7C8) == 0) continue;
        u32 rec = G_PREC + (u32)i * 0x3B8u;
        s32 model = pp_ld_s32(rec + 0xF4);
        if (model < 0 || pp_ld_s8(car + 0x7CC) == 2 || pp_ld_s8(car + 0x7DF) != 0) continue;
        u32 obj = pp_ld_u32(G_MODELS + (u32)((s32)(s16)model * 0x44) + 8);
        pp_st_f32(obj + 0x24, pp_ld_f32(rec + 8));
        pp_st_f32(obj + 0x28, pp_ld_f32(rec + 0xC));
        f32 y = pp_ld_f32(obj + 0x28);          /* ROM order: y re-read before z is stored */
        pp_st_f32(obj + 0x2C, pp_ld_f32(rec + 0x10));
        pp_st_f32(obj + 0x28, y + 0.25f);
        pp_call_v(0x8008D6B0u, "ii", "func_8008D6B0", 2, pp_ai(rec + 0x50), pp_ai(obj));
    }
}
